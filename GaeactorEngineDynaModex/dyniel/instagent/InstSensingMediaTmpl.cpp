#include "InstSensingMediaTmpl.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentCommon.h"
#include "InstFieldMedia.h"
#include "Instagent.h"

ifldmd::InstSensingMediaTmpl::InstSensingMediaTmpl(InstFieldMedia *fldmd, QObject *parent)
    : QObject(nullptr)
    , m_smds_modify_sig_func_callback(nullptr)
    , m_sense_update_immediately_func_callback(nullptr)
    , fieldmedia_(fldmd)
    , settings_(new InstSensingMediaSettingsBase(this, nullptr))
{
}

ifldmd::InstSensingMediaTmpl::~InstSensingMediaTmpl()
{
    DELETELATER_CONTAINER_MAP(this->smds_map_);
    this->smds_map_.clear();
    if(settings_)
    {
        settings_->deleteLater();
    }
}

void ifldmd::InstSensingMediaTmpl::from_json(const QJsonObject &jo)
{
    m_tmpl_obj = jo;
    settings()->from_json(jo);

//    smdtmpl_key_ = jo[c.key_smdtmpl_key].toString().toULongLong();
    InstFieldMediaKeys c;
    smdtmpl_key_ = jo[c.key_smd_modsig].toString();
    this->multiplier_ = jo[c.key_smd_multiplier].toInt(0);

    auto mode = jo[c.key_smd_mode].toInt();
    setInit_working_mode(static_cast<InstFieldMediaSensingMediaWorkingMode>(mode));
}

void ifldmd::InstSensingMediaTmpl::to_json(QJsonObject &jo)
{
    QJsonObject tjo = m_tmpl_obj;
    this->settings()->to_json(tjo);
    InstFieldMediaKeys c;
    jo[c.key_smd_multiplier] = this->multiplier_;
    tjo[c.key_smd_mode] = this->init_working_mode();
    jo = tjo;
}

ifldmd::InstFieldMedia *ifldmd::InstSensingMediaTmpl::fieldmedia() const
{
    return this->fieldmedia_;
}

ifldmd::InstSensingMediaSettingsBase *ifldmd::InstSensingMediaTmpl::settings() const
{
    return this->settings_;
}


namespace ifldmd {
InstFieldMediaSensingMediaWorkingMode InstSensingMediaTmpl::init_working_mode() const
{
    return init_working_mode_;
}

void InstSensingMediaTmpl::setInit_working_mode(InstFieldMediaSensingMediaWorkingMode newInit_working_mode)
{
    init_working_mode_ = newInit_working_mode;
}

QString InstSensingMediaTmpl::smdtmpl_key() const
{
    return smdtmpl_key_;
}

QList<SensingMediaIdType> InstSensingMediaTmpl::sensing_media_modsigs_ordered() const
{
    return sensing_media_modsigs_ordered_;
}

void InstSensingMediaTmpl::add_sensingmedia_modsigs_ordered(SensingMediaIdType ismd,
                                                            WAVE_PTY_USAGE_TYPE usage_type)
{
    this->fieldmedia()->instagent()->add_sensingmedia_index(ismd,
                                                            this->fieldmedia()->field_media_id(),
                                                            this->smdtmpl_key(),
                                                            usage_type);

    sensing_media_modsigs_ordered_.append(ismd);
}

void InstSensingMediaTmpl::remove_sensingmedia_modsigs_ordered(SensingMediaIdType ismd)
{
    this->fieldmedia()->instagent()->remove_sensingmedia_index(ismd);

    sensing_media_modsigs_ordered_.removeAll(ismd);
}

void InstSensingMediaTmpl::swap_sensingmedia_modsigs_ordered(SensingMediaIdType ismdold,
                                                             SensingMediaIdType ismdnew,
                                                             WAVE_PTY_USAGE_TYPE new_usage_type)
{
    auto index_old = this->sensing_media_modsigs_ordered_.indexOf(ismdold);
    if (index_old >= 0) {
        this->sensing_media_modsigs_ordered_.insert(index_old, ismdnew);
        this->fieldmedia()->instagent()->swap_sensingmedia_index(ismdold, ismdnew, new_usage_type);
    } else {
        this->add_sensingmedia_modsigs_ordered(ismdnew, new_usage_type);
        this->remove_sensingmedia_modsigs_ordered(ismdold);
    }
}

void InstSensingMediaTmpl::remove_all_sensingmedia_modsigs_ordered()
{
    for (auto ismd : this->sensing_media_modsigs_ordered_) {
        this->fieldmedia()->instagent()->remove_sensingmedia_index(ismd);
    }

    sensing_media_modsigs_ordered_.clear();
}

QHash<SensingMediaIdType, InstSensingMedia*> InstSensingMediaTmpl::sensing_medias()
{
    return this->smds_map_;
}

InstSensingMedia *InstSensingMediaTmpl::sensing_media_or_null(const SensingMediaIdType &modsig)
{
    if (this->smds_map_.contains(modsig)) {
        return this->smds_map_.value(modsig);
    } else {
        return nullptr;
    }
}

InstSensingMedia *InstSensingMediaTmpl::sensing_media_or_null_by_workingmode(InstFieldMediaSensingMediaWorkingMode workingmode)
{
    for(auto itor = this->smds_map_.begin(); itor != this->smds_map_.end(); itor++)
    {
        if(itor.value()->workingmode() == workingmode /*&& !itor.value()->is_valid()*/)
        {
            return itor.value();
        }
    }
    return nullptr;
}

bool InstSensingMediaTmpl::add_sensing_media(InstSensingMedia *smd)
{
    if (!smd) {
        return false;
    }
    auto modsig = smd->modulation_sig();
    if (this->smds_map_.contains(modsig)) {
        //std::cout<<"smds_modify_sig 1 "<<std::endl;
        deal_smds_modify_sig_func_callback();
        return false;
    }
    this->smds_map_.insert(modsig, smd);
    this->add_sensingmedia_modsigs_ordered(modsig, smd->usage_type());
    deal_smds_modify_sig_func_callback();

    //std::cout<<"smds_modify_sig 2 "<<std::endl;

    return true;
}

void InstSensingMediaTmpl::remove_sensing_media(const SensingMediaIdType &modsig)
{
    if (this->smds_map_.contains(modsig)) {
        auto smd = this->smds_map_.value(modsig);
        smd->deleteLater();
        this->smds_map_.remove(modsig);
        this->remove_sensingmedia_modsigs_ordered(modsig);
        deal_smds_modify_sig_func_callback();

        //std::cout<<"smds_modify_sig 3 "<<std::endl;

    }
}

void InstSensingMediaTmpl::remove_all_sensing_medias()
{
    this->remove_all_sensingmedia_modsigs_ordered();
    DELETELATER_CONTAINER_MAP(this->smds_map_);
    this->smds_map_.clear();
}

void InstSensingMediaTmpl::deal_sense_update_immediately_func_callback(const SensingMediaIdType &newModulation_sig)
{
    if(m_sense_update_immediately_func_callback)
    {
        m_sense_update_immediately_func_callback(newModulation_sig);
    }
}

void InstSensingMediaTmpl::set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback)
{
    m_sense_update_immediately_func_callback = std::move(_sense_update_immediately_func_callback);
}

SensingMediaIdType InstSensingMediaTmpl::create_sensingmedia(SensingMediaIdType modsig_assigned,
                                                             int index,
                                                             bool &ok)
{
    if (this->multiplier() != -1 && this->smds_map_.size() < this->multiplier()) {
        auto smd = new InstSensingMedia(this, nullptr);
        smd->set_sense_update_immediately_func_callback(std::bind(&InstSensingMediaTmpl::deal_sense_update_immediately_func_callback, this, std::placeholders::_1));
        smd->from_json(m_tmpl_obj);
        smd->set_modulation_sig(modsig_assigned);
        if(!this->add_sensing_media(smd))
        {
            delete smd;
        }
        ok = true;
        return modsig_assigned;
    }

    auto dig_in_recycled_smds_only = false;

    if (this->multiplier() != -1 // 不是无限感知域
        &&
        this->smds_map_.size() >= this->multiplier() // 当前感知域数量已经超过了最大值
        ) {
        // 已经超过了最大的感知域数量了，此时只能从回收感知域中拿到已经不再使用的感知域，后续的感知域信号处理方能维继
        dig_in_recycled_smds_only = true;
    }

    auto get_the_1st_recycled_sensingmedia = [this](){

        for (auto iter = this->recycled_smds_.begin();
             iter != this->recycled_smds_.end();) {
            if (iter.value()) {
                // 感知域已经被回收了
                auto modsig = iter.key();
//                iter++;
                //iter = this->recycled_smds_.erase(iter);
                return modsig;
            }
            iter++;
//            else {
//                // 在recycled_smds_容器中的感知域未被回收，要将这个感知域剔除
//                // ???
//                // TODO:
//                // ???
//                // CONCURRENT???
//                // ???
//            }
        }
        return SensingMediaIdType(-1);
    };


    // 首选是从当前的工作感知域中，获得第一个与工作模式一致的感知域
    auto index0 = -1;
    auto smd = dig_in_recycled_smds_only
                   ? sensing_media_or_null(get_the_1st_recycled_sensingmedia())
                   : nullptr;
    if(dig_in_recycled_smds_only && smd == nullptr) {
        // 此时已经没有任何富余的感知域可以用了，回收的感知域是空的，且没有新的感知域名额可以用，此时只能返回申请失败
        ok = false;
        return SensingMediaIdType(-1);
    }
    if (!dig_in_recycled_smds_only // 还有感知域的富余名额
        &&
        smd == nullptr // 感知域指纹是空的需要申请
        ) {
        // 修正非法的index值
        if (index < 0) {
            index = 0;
        }
        // 有可能还没得到
        for (auto modsig0 : this->sensing_media_modsigs_ordered()) {
            auto smd0 = this->sensing_media_or_null(modsig0);
            if (smd0) {
                index0++;
                if (index == index0) {
                    smd = new InstSensingMedia(*smd0, nullptr);
                    smd->set_sense_update_immediately_func_callback(std::bind(&InstSensingMediaTmpl::deal_sense_update_immediately_func_callback, this, std::placeholders::_1));
                    smd->from_json(m_tmpl_obj);
                    smd->set_modulation_sig(modsig_assigned);

                    this->add_sensing_media(smd);

                    break;
                }
            }
        }
    }

    // 如果没有从当前所有感知域中获得工作模式一致的感知域，那么使用存储配置完成初始化
    // 注意理论上，在ooda脚本中使用了某个工作模式，那么初始化的时候，必然有至少一个对应的工作模式
    // 例如在OODA脚本中的包含有FMD_WKMD_TRACKING模式，那么在
    if (!dig_in_recycled_smds_only // 还有感知域的富余名额
        &&
        smd == nullptr // 感知域指纹是空的需要申请
        ) {
        // use the stashed json to initialize
        smd = new InstSensingMedia(this, nullptr);
        smd->set_sense_update_immediately_func_callback(std::bind(&InstSensingMediaTmpl::deal_sense_update_immediately_func_callback, this, std::placeholders::_1));
        smd->from_json(m_tmpl_obj);
//        auto smdjo = this->smd_settings_stashed_.value(wkmd);
//        smd->from_json(smdjo);
        smd->set_modulation_sig(modsig_assigned);

        this->add_sensing_media(smd);
    }

    // 经过上述逻辑后, 如果感知域还是空的，说明申请有问题，返回异常
    if (smd == nullptr) {
        ok = false;
        return SensingMediaIdType(-1);
    }

    if (dig_in_recycled_smds_only) {
        // 是从回收中获得的modsig，此时要更新所有使用modsig作为id的容器
        // ???
        // TODO:
        // ???
        // CONCURRENT???
        // ???
        const auto modsig_old = smd->modulation_sig();
        smd->reset_runtime_state_for_reuse(modsig_assigned, this->init_working_mode());


        if (this->smds_map_.contains(modsig_old)) {
            this->smds_map_.remove(modsig_old);
            this->remove_sensingmedia_modsigs_ordered(modsig_old);
        }
        //this->remove_sensing_media(modsig_old);
        this->add_sensing_media(smd);

        this->swap_sensingmedia_modsigs_ordered(modsig_old, modsig_assigned, smd->usage_type());
        // ???
        // TODO:
        // ???
        // CONCURRENT???
        // ???
        this->recycled_smds_.remove(modsig_old);
        return modsig_assigned;
    } else {
        // ???
        // TODO:
        // ???
        // CONCURRENT???
        // ???

        const auto modsig = smd->modulation_sig();
        this->add_sensing_media(smd);
        return modsig;
    }
}


SensingMediaIdType InstSensingMediaTmpl::create_sensingmedia_auto(bool& ok)
{
#if 1
    return create_sensingmedia(iagnt::InstagentCommon::generate_random_positive_uint64(),
                               0,
                               ok);
#else
    return create_sensingmedia(smdtmpl_key().toULongLong(),
                               0,
                               ok);
#endif
}

void InstSensingMediaTmpl::recycle_sensingmedias()
{
    bool bUpdate = false;
    for(auto modsig : this->sensing_media_modsigs_ordered()) {
        auto smd = sensing_media_or_null(modsig);
        if (smd) {
            auto recyecled = smd->update_and_get_recycled();
            if (recyecled) {
                // ???
                // TODO:
                // ???
                // CONCURRENT???
                // ???
                this->recycled_smds_.insert(modsig, true);
                smd->set_workingmode(ifldmd::FMD_WKMD____SLEEP___);
                bUpdate = true;
            }
        }
    }
    if(bUpdate)
    {
        deal_smds_modify_sig_func_callback();

        //std::cout<<"smds_modify_sig 4 "<<std::endl;
    }
}

QString InstSensingMediaTmpl::smdtmpl_keyword() const
{
    return smdtmpl_keyword_;
}

int InstSensingMediaTmpl::multiplier() const
{
    return multiplier_;
}

QJsonObject InstSensingMediaTmpl::tmpl_obj() const
{
    return m_tmpl_obj;
}

void InstSensingMediaTmpl::deal_smds_modify_sig_func_callback()
{
    if(m_smds_modify_sig_func_callback)
    {
        m_smds_modify_sig_func_callback();
    }
}

void InstSensingMediaTmpl::set_smds_modify_sig_func_callback(smds_modify_sig_func_callback _smds_modify_sig_func_callback)
{
    m_smds_modify_sig_func_callback = std::move(_smds_modify_sig_func_callback);
}

}
