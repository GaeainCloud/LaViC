#include "InstFieldMedia.h"
#include "AosKernelCommon.h"
#include "InstSensingMedia.h"
#include "InstSensingMediaSettingsBase.h"
#include "Instagent.h"
#include "InstagentUtilities.h"
#include "runningmodeconfig.h"
#include "easy/profiler.h"
namespace ifldmd {


InstFieldMedia::InstFieldMedia(iagnt::Instagent* instagent, QObject *parent)
    : QObject(nullptr)
    , m_smds_modify_sig_func_callback(nullptr)
    , m_sense_update_immediately_func_callback(nullptr)
    , instagent_(instagent)
{
    m_bValid.store(false);
}

InstFieldMedia::~InstFieldMedia()
{
    DELETELATER_CONTAINER_MAP(this->smd_tmpls_map_);
}

void InstFieldMedia::from_json(const QJsonObject &jo)
{
    InstFieldMediaKeys c;
    auto smdsja = jo[c.key_smds].toArray();

    this->sensing_media_templates_ordered_.clear();
    DELETELATER_CONTAINER_MAP(this->smd_tmpls_map_);
    this->smd_tmpls_map_.clear();

    for (auto j = 0, n = smdsja.size(); j < n; ++j) {
        auto smdjo = smdsja.at(j).toObject();
        auto smdtmpl = new InstSensingMediaTmpl(this, nullptr);
        smdtmpl->from_json(smdjo);
        auto smdtmplkey = smdtmpl->smdtmpl_key();
        this->smd_tmpls_map_.insert(smdtmplkey, smdtmpl);
        this->sensing_media_templates_ordered_.append(smdtmplkey);

        smdtmpl->set_smds_modify_sig_func_callback(std::bind(&InstFieldMedia::deal_smds_modify_sig_func_callback,this));
        smdtmpl->set_sense_update_immediately_func_callback(std::bind(&InstFieldMedia::deal_sense_update_immediately_func_callback, this, std::placeholders::_1));
    }

    {
        this->ref_x_ = jo[c.key_fmd_offsetx].toDouble(0.0);
        this->ref_y_ = jo[c.key_fmd_offsety].toDouble(0.0);
        this->ref_z_ = jo[c.key_fmd_offsetz].toDouble(0.0);
        this->orient_ = static_cast<InstFieldMediaOrient>(jo[c.key_fmd_orient].toInt(FMD_ORIENT_HORIZON));
    }

    {
        this->m_sensorFusionUnitPlugin = jo["sensorFusionUnitPlugin"].toString();
        this->m_sensorFusionUnitPluginSettings = jo["sensorFusionUnitPluginSettings"].toString();
    }

    this->passive_ = jo[c.key_fmd_passive].toBool(false);
    this->keyword_ = jo[c.key_fmd_keyword].toString();
    this->key_ = jo[c.key_fmd_key].toString();

    if (this->passive_) {
        for (auto smdtmpl : qAsConst(this->smd_tmpls_map_)) {
            if (smdtmpl) {
                // 场域主动刷新的感知域跳过，当前sense只会生成被动感知域
                auto ok = false;
                smdtmpl->create_sensingmedia_auto(ok);
            }
        }
    }
    m_bValid.store(true);
}

void InstFieldMedia::to_json(QJsonObject &jo)
{
    InstFieldMediaKeys c;
    QJsonArray smdsja;
    for (auto smdidx : qAsConst(this->sensing_media_templates_ordered_)) {
        auto smdtmpl = this->smd_tmpls_map_[smdidx];
        QJsonObject smdjo;
        smdtmpl->to_json(smdjo);
        smdsja.append(smdjo);
    }
    jo[c.key_smds] = smdsja;

    {
        jo[c.key_fmd_offsetx] = this->ref_x_;
        jo[c.key_fmd_offsety] = this->ref_y_;
        jo[c.key_fmd_offsetz] = this->ref_z_;
        jo[c.key_fmd_orient] = this->orient();
    }

    jo[c.key_fmd_passive] = this->passive();
    jo[c.key_fmd_keyword] = this->keyword();
    jo[c.key_fmd_key] = this->key();

    jo["sensorFusionUnitPlugin"] = this->m_sensorFusionUnitPlugin ;
    jo["sensorFusionUnitPluginSettings"] = this->m_sensorFusionUnitPluginSettings;
}

void InstFieldMedia::position(double &lon, double &lat, double &hgt, int &ref)
{
    if (this->instagent_) {
        // if using parent instagent is not null, use ref_lon, ref_lat, ref_hgt as offset
        double parent_lon = 0.0;
        double parent_lat = 0.0;
        double parent_hgt = 0.0;
        int    parent_ref = 0;

        if (this->instagent_->lifespan_status() != iagnt::AgentLifeSpanInValid) {
            this->instagent_->position(parent_lon,
                                       parent_lat,
                                       parent_hgt,
                                       parent_ref);
        }


        iagnt::InstagentUtilities::xy2lonlat(this->ref_x_,
                                             this->ref_y_,
                                             parent_lon,
                                             parent_lat,
                                             lon,
                                             lat);
        hgt = parent_hgt + this->ref_z_;
        ref = parent_ref;
    } else {
        // if there is no parent agent
        // the parent lon,lat,hgt are (0,0,0)
        iagnt::InstagentUtilities::xy2lonlat(this->ref_x_,
                                             this->ref_y_,
                                             0,
                                             0,
                                             lon,
                                             lat);
        hgt = 0 + this->ref_z_;
        ref = 0;
    }

}

void InstFieldMedia::emit_passive_smd(const double &lon, \
                                      const double &lat, \
                                      const double &hgt, \
                                      const int &ref) {

    EASY_FUNCTION(profiler::colors::Navy)

    if (!m_bValid.load()) {
        return;
    }


    if (!passive()) {
        return;
    }

    // extract geojson and build H3 data streams
    // use iceoryx to emit to gaeactor(TM)
    for (auto smdtmpl : qAsConst(this->smd_tmpls_map_))
    {
        // 场域主动刷新的感知域跳过，当前sense只会生成被动感知域

        for (auto smdmodsig : smdtmpl->sensing_media_modsigs_ordered())
        {
            auto smd = smdtmpl->sensing_media_or_null(smdmodsig);
            if (smd)
            {
                auto wm = smd->workingmode();
                switch (wm)
                {

                case ifldmd::FMD_WKMD___SEARCH___:
                case ifldmd::FMD_WKMD_COARSETRACK:
                case ifldmd::FMD_WKMD___LOSTPRC__:
                case ifldmd::FMD_WKMD_REFLECTION_:
                {
                    auto _roll = 0.0;
                    auto _pitch = 0.0;
                    auto _azimuth = 0.0;
                    this->instagent()->attitude(_roll, _pitch, _azimuth);

                    // 获得感知域偏转参数
                    auto pch = smdtmpl->settings()->pch();
                    auto azm = smdtmpl->settings()->azm();
                    _pitch = _pitch + pch;
                    _azimuth = _azimuth + azm;

                    // 此处可以增加场域自己的调整跟踪之类的逻辑
                    // 默认逻辑跟飞机的方位角一致
                    auto sroll = 0.0;
                    auto spitch = 0.0;
                    auto sazimuth = 0.0;
                    iagnt::InstagentUtilities::agent_attitude_to_fieldmedia_attitude(_roll,
                                                                                     _pitch,
                                                                                     _azimuth,
                                                                                     sroll,
                                                                                     spitch,
                                                                                     sazimuth);
                    //                    smd->set_custom_radius(smdtmpl->settings()->radius());
                    smd->sense(lon, lat, hgt, ref, spitch, sazimuth);
                }
                break;
                case ifldmd::FMD_WKMD____SLEEP___:
                default:
                {
                }
                break;
                }
            }
        }
    }
}


iagnt::Instagent *InstFieldMedia::instagent() const
{
    return instagent_;
}

iagnt::Instagent *InstFieldMedia::agent() const
{
    return instagent_;
}


FieldMediaIndexType InstFieldMedia::field_media_id() const
{
    return field_media_id_;
}

void InstFieldMedia::set_field_media_id(int newField_media_id)
{
    field_media_id_ = newField_media_id;
}


SensingMediaIdType InstFieldMedia::create_sensingmedia(const InstFieldMediaSensingMediaWorkingMode &wkmd,
                                                       const QString& wkmdex,
                                                       SensingMediaIdType modsig_assigned,
                                                       int index,
                                                       bool& ok)
{
    if (wkmdex.trimmed().isEmpty()) {
        for (auto smdtmpl : this->smd_tmpls_map_) {
            if (smdtmpl->init_working_mode() == wkmd) {
                return smdtmpl->create_sensingmedia(modsig_assigned, index, ok);
            }
        }
    } else {
        for (auto smdtmpl : this->smd_tmpls_map_) {
            if (smdtmpl->init_working_mode() == wkmd && smdtmpl->smdtmpl_keyword().contains(wkmdex)) {
                return smdtmpl->create_sensingmedia(modsig_assigned, index, ok);
            }
        }
    }

    return SensingMediaIdType(-1);
}

InstSensingMedia *InstFieldMedia::sensingmedia_or_null(const SensingMediaIdType &modsig,
                                                       const QString& smdtmplkey)
{
    auto smdtmpl = this->sensingmediaTmpl_or_null(smdtmplkey);
    if (nullptr == smdtmpl)
    {
        return nullptr;
    }
    return smdtmpl->sensing_media_or_null(modsig);
}

InstSensingMediaTmpl *InstFieldMedia::sensingmediaTmpl_or_null(const QString &smdtmplkey)
{
    if (!this->smd_tmpls_map_.contains(smdtmplkey))
    {
        return nullptr;
    }
    return this->smd_tmpls_map_.value(smdtmplkey);
}

InstSensingMedia *InstFieldMedia::sensingmedia_or_null_by_workingmode(const QString &smdtmplkey,
                                                                      InstFieldMediaSensingMediaWorkingMode workingmode)
{
    auto smdtmpl = this->sensingmediaTmpl_or_null(smdtmplkey);
    if (nullptr == smdtmpl)
    {
        return nullptr;
    }
    return smdtmpl->sensing_media_or_null_by_workingmode(workingmode);
}

QString InstFieldMedia::keyword() const
{
    return keyword_;
}

void InstFieldMedia::setKeyword(const QString &newKeyword)
{
    keyword_ = newKeyword;
}

QString InstFieldMedia::key() const
{
    return key_;
}

void InstFieldMedia::setKey(const QString &newKey)
{
    key_ = newKey;
}

void InstFieldMedia::set_smds_modify_sig_func_callback(smds_modify_sig_func_callback _smds_modify_sig_func_callback)
{
    m_smds_modify_sig_func_callback = std::move(_smds_modify_sig_func_callback);
}

void InstFieldMedia::deal_smds_modify_sig_func_callback()
{
    if(m_smds_modify_sig_func_callback)
    {
        m_smds_modify_sig_func_callback();
    }
}

void InstFieldMedia::deal_sense_update_immediately_func_callback(const SensingMediaIdType &newModulation_sig)
{
    if(m_sense_update_immediately_func_callback)
    {
        m_sense_update_immediately_func_callback(newModulation_sig);
    }
}

void InstFieldMedia::set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback)
{
    m_sense_update_immediately_func_callback = std::move(_sense_update_immediately_func_callback);
}

InstFieldMediaOrient InstFieldMedia::orient() const
{
    return orient_;
}

QString InstFieldMedia::sensorFusionUnitPlugin() const
{
    return m_sensorFusionUnitPlugin;
}

QString InstFieldMedia::sensorFusionUnitPluginSettings() const
{
    return m_sensorFusionUnitPluginSettings;
}

void InstFieldMedia::getOffsets(double &offsetx, double &offsety, double &offsetz)
{
    offsetx = this->ref_x_;
    offsety = this->ref_y_;
    offsetz = this->ref_z_;
}

//std::vector<std::tuple<FieldMediaIndexType, SensingMediaIdType, WAVE_PTY_USAGE_TYPE>> InstFieldMedia::getSensingMediaIds()
//{
//    std::vector<std::tuple<FieldMediaIndexType, SensingMediaIdType,WAVE_PTY_USAGE_TYPE>> ret;

//    for (auto smdtmpl : qAsConst(this->smd_tmpls_map_)) {
//        // 场域主动刷新的感知域跳过，当前sense只会生成被动感知域

//        for (auto smdmodsig : smdtmpl->sensing_media_modsigs_ordered()) {
//            auto smd = smdtmpl->sensing_media_or_null(smdmodsig);
//            if (smd) {
//                SensingMediaIdType _id = smd->modulation_sig();
//                WAVE_PTY_USAGE_TYPE usage_type = smd->usage_type();
//                std::tuple<FieldMediaIndexType, SensingMediaIdType, WAVE_PTY_USAGE_TYPE> value = std::make_tuple(field_media_id_, _id, usage_type);
//                ret.emplace_back(std::move(value));
//            }
//        }
//    }
//    return ret;

//}

void InstFieldMedia::recycle_sensingmedias()
{
    if (!m_bValid.load()) {

        return;
    }
    for (auto smdtmpl : qAsConst(this->smd_tmpls_map_)) {
        // 场域主动刷新的感知域跳过，当前sense只会生成被动感知域
        smdtmpl->recycle_sensingmedias();
    }
}

bool InstFieldMedia::passive() const
{
    return passive_;
}

void InstFieldMedia::set_passive(bool new_passive)
{
    passive_ = new_passive;
}


}
