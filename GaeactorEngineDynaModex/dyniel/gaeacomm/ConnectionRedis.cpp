#include <functional>
#include <iostream>
#include "ConnectionRedis.h"

#include "redismanager.h"
#include "AosKernelCommon.h"
#include "GengineCommon.h"

#include "internal_transformdata_define.h"
#include "easy/profiler.h"
#include "src/OriginalDateTime.h"
#include "settingsconfig.h"
#include "GaeaComm.h"

#include "TaskThreadPool.h"
#define DECLARE_VARIABLE(VARNAME)\
std::string ConnectionRedis::m_##VARNAME=#VARNAME;

#define DECLARE_VARIABLE_QS(VARNAME)\
QString ConnectionRedis::m_##VARNAME=#VARNAME;
namespace gaeacomm {

/////////////////////////////////////////////////////////////////////////////////////////////////////

DECLARE_VARIABLE(base_log_dir);
DECLARE_VARIABLE(commclusterservice_sets);
DECLARE_VARIABLE(commphysicallayerservice_sets);
DECLARE_VARIABLE(sensorclusterservice_sets);
DECLARE_VARIABLE(cognitiveclusterservice_sets);
DECLARE_VARIABLE(doctrineclusterservice_sets);
DECLARE_VARIABLE(gaeactorhub_sets);
DECLARE_VARIABLE(gaeactorhub_);
DECLARE_VARIABLE(gaeactorhub_simparams_);
DECLARE_VARIABLE(iffcode_);
DECLARE_VARIABLE(iffcode_sensor_fusion_unit_id);
DECLARE_VARIABLE(ooda_);
DECLARE_VARIABLE(agent_);
DECLARE_VARIABLE(modsig_);
DECLARE_VARIABLE(parent_);
DECLARE_VARIABLE(child_);

DECLARE_VARIABLE_QS(tgtfsn_id_);

DECLARE_VARIABLE_QS(o1_senseby);
DECLARE_VARIABLE_QS(o1_sampledby);
DECLARE_VARIABLE_QS(o2_cgntvifftransponder_threat);
DECLARE_VARIABLE_QS(o2_cgntvifftransponder_nothreat);
DECLARE_VARIABLE_QS(o2_cgntvifftransponder_unkown);
DECLARE_VARIABLE_QS(o2_commstacktargeting);
DECLARE_VARIABLE_QS(o2_iffrequest);
DECLARE_VARIABLE_QS(o2_iffresponse);
DECLARE_VARIABLE_QS(o2_iffgeneral);
DECLARE_VARIABLE_QS(d_handletarget);
DECLARE_VARIABLE_QS(a_lifeend);
DECLARE_VARIABLE_QS(a_explode);
DECLARE_VARIABLE_QS(a_launch);
DECLARE_VARIABLE_QS(a_intercept);
DECLARE_VARIABLE_QS(a_suppress);
DECLARE_VARIABLE_QS(a_interfere);

ConnectionRedis &ConnectionRedis::getInstance()
{
    // use Myers singleton pattern
    static ConnectionRedis instance;

    return instance;
}

ConnectionRedis::ConnectionRedis()
    :m_boodapub_locked(false),
    m_deal_ooda_data_callback(nullptr)
{
    UINT32 usingThreads = 1;
    m_ooda_processor = new threadpoolutils::ThreadPoolProcessor<tagOODAItem>(" ooda_processor ",usingThreads);
    m_ooda_processor->set_deal_event_func_callback(std::bind(&ConnectionRedis::deal_ooda_event_callback, this,std::placeholders::_1));
}

ConnectionRedis::~ConnectionRedis()
{
    if(m_ooda_processor)
    {
        delete m_ooda_processor;
    }
}


std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ConnectionRedis::getCollaborateAgentids(const UINT64 &agentid)
{
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ret;
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> childagents = getAttachChildAgentids(agentid);
    std::string agent_bid_iffcode_str;
    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid).toStdString(), PLACEHOLDER_IFFCODE_FIELD_STR, agent_bid_iffcode_str))
    {
        auto iffcode = QString::fromStdString(agent_bid_iffcode_str);
        QString iffcode_hash_key = gaeacomm::ConnectionRedis::get_iffcode_head_key(iffcode);

        auto _iffcode_field_head_prefix = QString::fromStdString(gaeacomm::ConnectionRedis::get_iffcode_sensor_fusion_unit_id());
        std::unordered_map<QString,std::string> collborate_hashmap_val;
        RedisManager::getInstance().get_hash_map(iffcode_hash_key.toStdString(), collborate_hashmap_val);

        for(auto collborate_itor = collborate_hashmap_val.begin(); collborate_itor != collborate_hashmap_val.end(); collborate_itor++)
        {
            if(collborate_itor->first.startsWith(_iffcode_field_head_prefix))
            {
                continue;
            }
            UINT64 collborate_agentid = collborate_itor->first.toULongLong();
            auto chidagents_itor = std::find_if(childagents.begin(),
                                                childagents.end(),[&collborate_agentid](const std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                    return std::get<0>(vt) == collborate_agentid;
                                                });
            if(chidagents_itor != childagents.end())
            {
                ret.push_back(std::make_tuple(collborate_agentid, std::get<1>(*chidagents_itor) ));
            }
            else
            {
                ret.push_back(std::make_tuple(collborate_agentid, E_AGENT_RELATIONSHIP_CHILD_COLLABORATE));
            }
        }
    }
    return ret;
}

std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ConnectionRedis::getAttachChildAgentids(const UINT64 &agentid, bool isAttached, bool bContainsParent)
{
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> ret;
    auto attach_child_prefix = gaeacomm::ConnectionRedis::get_child_();
    auto attach_parent_prefix = gaeacomm::ConnectionRedis::get_parent_();

    auto get_attachs=[&](const QString& key,const std::string& patternfield,bool bChild)
    {
        std::unordered_map<QString,std::string> attach_hashmap_val;
        attach_hashmap_val = RedisManager::getInstance().get_hscan_match_key(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid).toStdString(),
                                                                             patternfield);

        for(auto attachchilditor = attach_hashmap_val.begin(); attachchilditor != attach_hashmap_val.end(); attachchilditor++)
        {
            QString chidagent_str_val = attachchilditor->first.mid(patternfield.size(), attachchilditor->first.size() - patternfield.size());
            auto jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(attachchilditor->second));
            bool bAttach = jsonobj.value("attachstatus").toBool();
            if(bAttach)
            {
                ret.push_back(std::make_tuple(chidagent_str_val.toULongLong(), bChild ? E_AGENT_RELATIONSHIP_CHILD_ATTACH : E_AGENT_RELATIONSHIP_PARENT_ATTACH));
            }
            else
            {
                if(!isAttached)
                {
                    ret.push_back(std::make_tuple(chidagent_str_val.toULongLong(), bChild ? E_AGENT_RELATIONSHIP_CHILD_DETACH : E_AGENT_RELATIONSHIP_PARENT_DETACH));
                }
            }
        }
    };
    get_attachs(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid), attach_child_prefix, true);
    if(bContainsParent)
    {
        get_attachs(gaeacomm::ConnectionRedis::get_attach_hash_head_key(agentid), attach_parent_prefix, false);
    }
    return ret;
}


std::optional<LocationInformationBase> ConnectionRedis::get_agent_location(const UINT64 &agentid)
{
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(LOCATION_STR);
    std::string val;
    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agentid).toStdString(),
                                             _hash_field_handling_agnt_ids_hase_threat_status_key,
                                             val))
    {
        if(val.size() == sizeof(gaeacomm::LocationInformationBase))
        {
            gaeacomm::LocationInformationBase sc;
            memcpy(&sc, val.c_str(),sizeof(gaeacomm::LocationInformationBase));
            if(sc.bvalid_)
            {
                return sc;
            }
        }
    }
    return std::nullopt;
}

void ConnectionRedis::update_agent_location(const UINT64 &agentid, const LocationInformationBase &location)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    std::string _hash_field_handling_agnt_ids_hase_location_key = std::string(LOCATION_STR);
    RedisManager::getInstance().set_hashkey_binary(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agentid).toStdString(),
                                                   _hash_field_handling_agnt_ids_hase_location_key,
                                                   (BYTE*)&location,
                                                   sizeof(gaeacomm::LocationInformationBase));
}

void ConnectionRedis::set_deal_ooda_data_callback(deal_ooda_data_callback _deal_ooda_data_callback)
{
    m_deal_ooda_data_callback = std::move(_deal_ooda_data_callback);
}

QString ConnectionRedis::get_iffcode_head_key(const QString &iffcode)
{
    return QString("%1%2").arg(QString::fromStdString(get_iffcode_())).arg(iffcode);
}

QString ConnectionRedis::get_iffcode_field_head_key(const uint64_t &id)
{
    return QString("%1_%2").arg(QString::fromStdString(get_iffcode_sensor_fusion_unit_id())).arg(id);
}

QString ConnectionRedis::get_agent_hash_head_key(const uint64_t& agentid)
{
    return QString("%1%2").arg(QString::fromStdString(get_agent_())).arg(agentid);
}

QString ConnectionRedis::get_modsig_hash_head_key(const uint64_t& modsigid)
{
    return QString("%1%2").arg(QString::fromStdString(get_modsig_())).arg(modsigid);
}

QString ConnectionRedis::get_attach_hash_head_key(const uint64_t& agentid)
{
    return QString("%1%2").arg(QString::fromStdString(get_parent_())).arg(agentid);
}

QString ConnectionRedis::get_attach_hash_field_head_key(const uint64_t& agentid)
{
    return QString("%1%2").arg(QString::fromStdString(get_child_())).arg(agentid);
}

QString ConnectionRedis::get_ooda_head_key(const QString &src, const QString &dst)
{
    return QString("%1/%2/%3").arg(QString::fromStdString(get_ooda_())).arg(src).arg(dst);
}

QString ConnectionRedis::get_tgtfsn_id_key(const quint64 &target_index, const uint64_t &handlehashkey)
{
    return QString("%1%2_%3").arg(get_tgtfsn_id_()).arg(target_index).arg(handlehashkey);
}

std::optional<std::string> ConnectionRedis::get_iffcode_fusion_id(const QString &iffcode)
{
    std::string fusion_id;
    if(RedisManager::getInstance().get_hash(iffcode.toStdString(),
                                             gaeacomm::ConnectionRedis::get_iffcode_sensor_fusion_unit_id(),
                                             fusion_id))
    {
        return fusion_id;
    }
    return std::nullopt;
}

std::optional<std::string> ConnectionRedis::get_fusion_id_iffcode(const QString &fusion_id)
{
    std::string iffcode;
    if(RedisManager::getInstance().get_hash(fusion_id.toStdString(),
                                             gaeacomm::ConnectionRedis::get_iffcode_(),
                                             iffcode))
    {
        return iffcode;
    }
    return std::nullopt;
}


void ConnectionRedis::update_ooda_trigger()
{
    tagOODAItem _tagOODAItem;
    _tagOODAItem.m_process_type = E_OODA_PROCESS_TYPE_TRIGGER;
    if(m_ooda_processor)
    {
        m_ooda_processor->appendEvent(std::move(_tagOODAItem));
    }
}

void ConnectionRedis::update_ooda_trigger_publish(const QString &hashkey, const QString &fieldkey, const QString &status)
{
    if(m_boodapub_locked)
    {
        return;
    }
    QJsonObject oodainfoobj;

    std::string hashkey_hostgroupname = RedisManager::getInstance().get_key_hostgroupname(hashkey.toStdString());
    oodainfoobj.insert("src_dst_hashkey", QString::fromStdString(hashkey_hostgroupname));
    oodainfoobj.insert("ooda_type_fieldkey",fieldkey);
    oodainfoobj.insert("ooda_status",status);
    oodainfoobj.insert("ooda_status_content","");
    std::string oodainfo = aos::AosKernelCommon::json_object_to_string(oodainfoobj).toStdString();
    RedisManager::getInstance().publish("update_ooda",oodainfo,true);
}

void ConnectionRedis::deal_update_ooda_trigger()
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    UINT64 current_time_stamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
//    QMutexLocker locker(&m_ooda_update_frames_mutex);
    auto itor = m_ooda_update_frames.begin();
    while(itor != m_ooda_update_frames.end())
    {
        const OODA_KEY& _OODA_KEY = itor->first;

        QString oodapair = gaeacomm::ConnectionRedis::get_ooda_head_key(_OODA_KEY.src, _OODA_KEY.dst);
        tagUpdateParam& _tagUpdateParam = itor->second;
        if(_tagUpdateParam.bUpdatePeriod)
        {
            if(_tagUpdateParam.bValid)
            {
                if(fabs(current_time_stamp - _tagUpdateParam.updatetimestamp) > SettingsConfig::getInstance().ooda_invalid_timeout())
                {
                    _tagUpdateParam.bValid = false;
                    update_ooda_trigger_publish(oodapair, _OODA_KEY.ooda_type, "remove_by_period_tirgger");
#if 1
                    _tagUpdateParam.content["ooda_status"] = "remove";
                    double update_sim_time = 0.0;
                    QString update_utc_begin = "";
                    double update_physics_timee = 0.0;
#ifdef USING_TRANS_BY_ECAL
                    gaeacomm::simparam _simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
                    update_sim_time = _simparam.sim_timestamp;
                    update_utc_begin = QString::number(_simparam.utc_timestamp_begin);
                    update_physics_timee = _simparam.physics_timestamp;
#else
                    std::string sim_params;
                    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                                             gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                                             sim_params))
                    {
                        QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(sim_params));
                        update_sim_time = jsonobj.value("sim_timestamp").toDouble();
                        update_physics_timee = jsonobj.value("physics_timestamp").toDouble();
                        update_utc_begin = jsonobj.value("utc_timestamp_begin").toString();
                    }
#endif
                    _tagUpdateParam.content["update_sim_time"] = update_sim_time;
                    _tagUpdateParam.content["update_utc_begin"] = update_utc_begin;
                    _tagUpdateParam.content["update_physics_time"] = update_physics_timee;
                    std::string oodainfo = aos::AosKernelCommon::json_object_to_string(_tagUpdateParam.content).toStdString();
                    RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                                         _OODA_KEY.ooda_type.toStdString(),
                                                         oodainfo);
#else
                    RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                                         _OODA_KEY.ooda_type.toStdString(),
                                                         "",false);
#endif
                    itor =  m_ooda_update_frames.erase(itor);
                    continue;
                }
                else
                {
                    double update_sim_time = 0.0;
                    QString update_utc_begin = 0;
                    double update_physics_timee = 0.0;
#ifdef USING_TRANS_BY_ECAL
                    gaeacomm::simparam _simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
                    update_sim_time = _simparam.sim_timestamp;
                    update_utc_begin = QString::number(_simparam.utc_timestamp_begin);
                    update_physics_timee = _simparam.physics_timestamp;
#else
                    std::string sim_params;
                    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                                             gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                                             sim_params))
                    {
                        QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(sim_params));
                        update_sim_time = jsonobj.value("sim_timestamp").toDouble();
                        update_physics_timee = jsonobj.value("physics_timestamp").toDouble();
                        update_utc_begin = jsonobj.value("utc_timestamp_begin").toString();
                    }
#endif
                    _tagUpdateParam.content["update_sim_time"] = update_sim_time;
                    _tagUpdateParam.content["update_utc_begin"] = update_utc_begin;
                    _tagUpdateParam.content["update_physics_time"] = update_physics_timee;
                }
                update_ooda_trigger_publish(oodapair, _OODA_KEY.ooda_type, "update_by_period_tirgger");
            }
        }
        else
        {
#if 0
            update_ooda_trigger_publish(oodapair, _OODA_KEY.ooda_type, "update_by_single_tirgger");
#endif
        }
        itor++;
    }
}

void ConnectionRedis::deal_update_status_trigger_publish(const QString &status,const QString &status_content)
{
    QJsonObject oodainfoobj;
    oodainfoobj.insert("src_dst_hashkey","");
    oodainfoobj.insert("ooda_type_fieldkey","");
    oodainfoobj.insert("ooda_status",status);
    oodainfoobj.insert("ooda_status_content",status_content);
    std::string oodainfo = aos::AosKernelCommon::json_object_to_string(oodainfoobj).toStdString();
    RedisManager::getInstance().publish("update_ooda",oodainfo,true);
    if(status == "finished")
    {
        m_boodapub_locked = true;
    }
    else
    {
        m_boodapub_locked = false;
    }
}

void ConnectionRedis::deal_update_ooda_content(const QString &src, const QString &dst, const QString &ooda_type, const double &src_lon, const double &src_lat, const double &src_hgt, const int &src_ref, const double &src_sim_timestamp, const double &dst_lon, const double &dst_lat, const double &dst_hgt, const int &dst_ref, const double &dst_sim_timestamp, bool bUpdatePeriod)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(m_boodapub_locked)
    {
        return;
    }
    OODA_KEY _OODA_KEY{src, dst, ooda_type};
    bool dealUpdateToRedis = false;
    bool bAppend = false;
    QString ooda_status;
//    QMutexLocker locker(&m_ooda_update_frames_mutex);
    auto itor = m_ooda_update_frames.find(_OODA_KEY);
    if(itor == m_ooda_update_frames.end())
    {
        tagUpdateParam _tagUpdateParam{bUpdatePeriod, 1, stdutils::OriDateTime::getCurrentUTCTimeStampMSecs(), true};
        m_ooda_update_frames.insert(std::make_pair(_OODA_KEY, std::move(_tagUpdateParam)));
        dealUpdateToRedis = true;
        bAppend = true;
        if(_tagUpdateParam.bUpdatePeriod)
        {
            ooda_status = "add_by_period_tirgger";
        }
        else
        {
            ooda_status = "add_by_single_tirgger";
        }
    }
    else
    {
        tagUpdateParam& _tagUpdateParam = itor->second;
        _tagUpdateParam.bUpdatePeriod = bUpdatePeriod;

        _tagUpdateParam.updatetimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        _tagUpdateParam.bValid = true;

        if(_tagUpdateParam.bUpdatePeriod)
        {
            _tagUpdateParam.updatetimeFrames++;
            if(_tagUpdateParam.updatetimeFrames % SettingsConfig::getInstance().ooda_update_times() == 0)
            {
                dealUpdateToRedis = true;
                ooda_status = "update_by_period_tirgger";
            }
        }
        else
        {
            _tagUpdateParam.updatetimeFrames = 1;
            dealUpdateToRedis = true;
            bAppend = true;
            ooda_status = "add_by_single_tirgger";
        }
    }

    if(dealUpdateToRedis)
    {
        QJsonObject ooda_content;
        ooda_content.insert("src_lon",src_lon);
        ooda_content.insert("src_lat",src_lat);
        ooda_content.insert("src_hgt",src_hgt);
        ooda_content.insert("src_ref",src_ref);
        ooda_content.insert("src_sim_time",src_sim_timestamp);

        QJsonObject src_params;
        if(ooda_type == gaeacomm::ConnectionRedis::get_a_lifeend())
        {
            src_params.insert("hp",0.0);
        }
        else
        {
            src_params.insert("hp",100.0);
        }
        ooda_content.insert("src_status",src_params);

        ooda_content.insert("dst_lon",dst_lon);
        ooda_content.insert("dst_lat",dst_lat);
        ooda_content.insert("dst_hgt",dst_hgt);
        ooda_content.insert("dst_ref",dst_ref);
        ooda_content.insert("dst_sim_time",dst_sim_timestamp);
        QJsonObject dst_status;
        if(ooda_type == gaeacomm::ConnectionRedis::get_a_lifeend())
        {
            dst_status.insert("hp",0.0);
        }
        else
        {
            dst_status.insert("hp",100.0);
        }
        ooda_content.insert("dst_status",dst_status);

        ooda_content.insert("update_time",QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()));

        double update_sim_time = 0.0;
        QString update_utc_begin = 0;
        double update_physics_timee = 0.0;
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::simparam _simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
        update_sim_time = _simparam.sim_timestamp;
        update_utc_begin = QString::number(_simparam.utc_timestamp_begin);
        update_physics_timee = _simparam.physics_timestamp;
#else
        std::string sim_params;
        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                                 gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                                 sim_params))
        {
            QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(sim_params));
            update_sim_time = jsonobj.value("sim_timestamp").toDouble();
            update_physics_timee = jsonobj.value("physics_timestamp").toDouble();
            update_utc_begin = jsonobj.value("utc_timestamp_begin").toString();
        }
#endif
        ooda_content.insert("update_sim_time", update_sim_time);
        ooda_content.insert("update_utc_begin", update_utc_begin);
        ooda_content.insert("update_physics_time",  update_physics_timee);

        QJsonObject oodainfoobj;
        oodainfoobj.insert("src", src);
        oodainfoobj.insert("dst",dst);
#ifdef USING_TRANS_BY_ECAL
        auto src_iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(src.toULongLong());
        if(src_iffcode.has_value())
        {
            oodainfoobj.insert("src_iffcode", QString::fromStdString(src_iffcode.value()));
        }
        else
        {
            oodainfoobj.insert("src_iffcode", "");
        }
        auto dst_iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(dst.toULongLong());
        if(dst_iffcode.has_value())
        {
            oodainfoobj.insert("dst_iffcode", QString::fromStdString(dst_iffcode.value()));
        }
        else
        {
            oodainfoobj.insert("dst_iffcode", "");
        }
#else
        oodainfoobj.insert("src_iffcode", "");
        oodainfoobj.insert("dst_iffcode","");
#endif

        oodainfoobj.insert("ooda_type",ooda_type);
        oodainfoobj.insert("ooda_content",ooda_content);
        oodainfoobj.insert("ooda_status",ooda_status);


        std::string oodainfo = aos::AosKernelCommon::json_object_to_string(oodainfoobj).toStdString();
        QString oodapair = gaeacomm::ConnectionRedis::get_ooda_head_key(src,dst);
        RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                             ooda_type.toStdString(),
                                             oodainfo);
#if 1
        m_ooda_update_frames[_OODA_KEY].content = std::move(oodainfoobj);
#endif
    }

    if(bAppend)
    {
        QString oodapair = gaeacomm::ConnectionRedis::get_ooda_head_key(src,dst);
        update_ooda_trigger_publish(oodapair, ooda_type, ooda_status);
    }
    return;
}

void ConnectionRedis::deal_remove_ooda_content(const QString &src, const QString &dst, const QString &ooda_type)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    if(m_boodapub_locked)
    {
        return;
    }

    OODA_KEY _OODA_KEY{src, dst, ooda_type};
    QString oodapair = gaeacomm::ConnectionRedis::get_ooda_head_key(src,dst);
    QJsonObject content;
    bool has_content = false;

    auto itor = m_ooda_update_frames.find(_OODA_KEY);
    if(itor != m_ooda_update_frames.end())
    {
        content = itor->second.content;
        has_content = true;
        m_ooda_update_frames.erase(itor);
    }
    else
    {
        std::string oodainfo;
        if(RedisManager::getInstance().get_hash(oodapair.toStdString(),
                                                 ooda_type.toStdString(),
                                                 oodainfo))
        {
            content = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(oodainfo));
            has_content = !content.isEmpty();
        }
    }

    if(has_content)
    {
        content["ooda_status"] = "remove";
        double update_sim_time = 0.0;
        QString update_utc_begin = "";
        double update_physics_timee = 0.0;
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::simparam _simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
        update_sim_time = _simparam.sim_timestamp;
        update_utc_begin = QString::number(_simparam.utc_timestamp_begin);
        update_physics_timee = _simparam.physics_timestamp;
#else
        std::string sim_params;
        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                                 gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                                 sim_params))
        {
            QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(sim_params));
            update_sim_time = jsonobj.value("sim_timestamp").toDouble();
            update_physics_timee = jsonobj.value("physics_timestamp").toDouble();
            update_utc_begin = jsonobj.value("utc_timestamp_begin").toString();
        }
#endif
        content["update_sim_time"] = update_sim_time;
        content["update_utc_begin"] = update_utc_begin;
        content["update_physics_time"] = update_physics_timee;

        std::string oodainfo = aos::AosKernelCommon::json_object_to_string(content).toStdString();
        RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                             ooda_type.toStdString(),
                                             oodainfo);
    }

    update_ooda_trigger_publish(oodapair, ooda_type, "remove_by_period_tirgger");
}

void ConnectionRedis::deal_reset_ooda_update_frames()
{
    //QMutexLocker locker(&m_ooda_update_frames_mutex);
    m_boodapub_locked = false;
    auto itor = m_ooda_update_frames.begin();
    while(itor != m_ooda_update_frames.end())
    {
        const OODA_KEY& _OODA_KEY = itor->first;

        QString oodapair = gaeacomm::ConnectionRedis::get_ooda_head_key(_OODA_KEY.src, _OODA_KEY.dst);
        tagUpdateParam& _tagUpdateParam = itor->second;
        if(_tagUpdateParam.bValid)
        {
            update_ooda_trigger_publish(oodapair, _OODA_KEY.ooda_type, "clear");
#if 0
            _tagUpdateParam.content["ooda_status"] = "clear";

            double update_sim_time = 0.0;
            QString update_utc_begin = 0;
            double update_physics_timee = 0.0;
#ifdef USING_TRANS_BY_ECAL
                    gaeacomm::simparam _simparam = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
                    update_sim_time = _simparam.sim_timestamp;
                    update_utc_begin = QString::number(_simparam.utc_timestamp_begin);
                    update_physics_timee = _simparam.physics_timestamp;
#else
                    std::string sim_params;
                    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),
                                                             gaeacomm::ConnectionRedis::get_gaeactorhub_simparams_()+SettingsConfig::getInstance().gaeactor_hub_http_url().toStdString(),
                                                             sim_params))
                    {
                        QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(sim_params));
                        update_sim_time = jsonobj.value("sim_timestamp").toDouble();
                        update_physics_timee = jsonobj.value("physics_timestamp").toDouble();
                        update_utc_begin = jsonobj.value("utc_timestamp_begin").toString();
                    }
#endif
            _tagUpdateParam.content["update_sim_time"] = update_sim_time;
            _tagUpdateParam.content["update_utc_begin"] = update_utc_begin;
            _tagUpdateParam.content["update_physics_time"] = update_physics_timee;

            std::string oodainfo = aos::AosKernelCommon::json_object_to_string(_tagUpdateParam.content).toStdString();
            RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                                 _OODA_KEY.ooda_type.toStdString(),
                                                 oodainfo);
#else
            RedisManager::getInstance().set_hash(oodapair.toStdString(),
                                                 _OODA_KEY.ooda_type.toStdString(),
                                                 "",false);
#endif
        }
        itor++;
    }
    m_ooda_update_frames.clear();
}

void ConnectionRedis::update_status_trigger_publish(const QString& status, const QString& status_content)
{
    tagOODAItem _tagOODAItem;
    _tagOODAItem.m_process_type = E_OODA_PROCESS_TYPE_PUBLISH;
    _tagOODAItem.m_status = status;
    _tagOODAItem.m_status_content = status;
    if(m_ooda_processor)
    {
        m_ooda_processor->appendEvent(std::move(_tagOODAItem));
    }

}

void ConnectionRedis::update_ooda_content(const QString &src,
                                          const QString &dst,
                                          const QString &ooda_type,
                                          const double &src_lon,
                                          const double &src_lat,
                                          const double &src_hgt,
                                          const int &src_ref,
                                          const double &src_sim_timestamp,
                                          const double &dst_lon,
                                          const double &dst_lat,
                                          const double &dst_hgt,
                                          const int &dst_ref,
                                          const double &dst_sim_timestamp,
                                          bool bUpdatePeriod)
{
    tagOODAItem _tagOODAItem;
    _tagOODAItem.m_process_type = E_OODA_PROCESS_TYPE_UPDATE;

    _tagOODAItem.src = src;
    _tagOODAItem.dst = dst;
    _tagOODAItem.ooda_type = ooda_type;
    _tagOODAItem.src_lon = src_lon;
    _tagOODAItem.src_lat = src_lat;
    _tagOODAItem.src_hgt = src_hgt;
    _tagOODAItem.src_ref = src_ref;
    _tagOODAItem.src_sim_timestamp = src_sim_timestamp;
    _tagOODAItem.dst_lon = dst_lon;
    _tagOODAItem.dst_lat = dst_lat;
    _tagOODAItem.dst_hgt = dst_hgt;
    _tagOODAItem.dst_ref = dst_ref;
    _tagOODAItem.dst_sim_timestamp = dst_sim_timestamp;
    _tagOODAItem.bUpdatePeriod = bUpdatePeriod;

    if(m_deal_ooda_data_callback)
    {
        m_deal_ooda_data_callback(_tagOODAItem);
    }
    if(m_ooda_processor)
    {
        m_ooda_processor->appendEvent(std::move(_tagOODAItem));
    }
}

void ConnectionRedis::remove_ooda_content(const QString &src,
                                          const QString &dst,
                                          const QString &ooda_type)
{
    tagOODAItem _tagOODAItem;
    _tagOODAItem.m_process_type = E_OODA_PROCESS_TYPE_REMOVE;
    _tagOODAItem.src = src;
    _tagOODAItem.dst = dst;
    _tagOODAItem.ooda_type = ooda_type;

    if(m_deal_ooda_data_callback)
    {
        m_deal_ooda_data_callback(_tagOODAItem);
    }
    if(m_ooda_processor)
    {
        m_ooda_processor->appendEvent(std::move(_tagOODAItem));
    }
}


void ConnectionRedis::reset_ooda_update_frames()
{
    tagOODAItem _tagOODAItem;
    _tagOODAItem.m_process_type = E_OODA_PROCESS_TYPE_RESET;
    if(m_ooda_processor)
    {
        m_ooda_processor->appendEvent(std::move(_tagOODAItem));
    }
}

void ConnectionRedis::deal_ooda_event_callback(const tagOODAItem &eventdata)
{
    switch(eventdata.m_process_type)
    {

    case E_OODA_PROCESS_TYPE_UPDATE:
    {
        deal_update_ooda_content(eventdata.src,
                                 eventdata.dst,
                                 eventdata.ooda_type,
                                 eventdata.src_lon,
                                 eventdata.src_lat,
                                 eventdata.src_hgt,
                                 eventdata.src_ref,
                                 eventdata.src_sim_timestamp,
                                 eventdata.dst_lon,
                                 eventdata.dst_lat,
                                 eventdata.dst_hgt,
                                 eventdata.dst_ref,
                                 eventdata.dst_sim_timestamp,
                                 eventdata.bUpdatePeriod);
    }
    break;
    case E_OODA_PROCESS_TYPE_TRIGGER:
    {
        deal_update_ooda_trigger();
    }
    break;
    case E_OODA_PROCESS_TYPE_PUBLISH:
    {
        deal_update_status_trigger_publish(eventdata.m_status, eventdata.m_status_content);
    }
    break;
    case E_OODA_PROCESS_TYPE_RESET:
    {
        deal_reset_ooda_update_frames();
    }
    break;
    case E_OODA_PROCESS_TYPE_REMOVE:
    {
        deal_remove_ooda_content(eventdata.src,
                                 eventdata.dst,
                                 eventdata.ooda_type);
    }
    break;
    }

}


}
