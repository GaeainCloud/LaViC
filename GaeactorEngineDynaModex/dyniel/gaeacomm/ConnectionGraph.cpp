#include "ConnectionGraph.h"

//#include <sqlite_orm/sqlite_orm.h>
#include "redismanager.h"
#include "AosKernelCommon.h"
#include "GengineCommon.h"

#include "internal_transformdata_define.h"
#include "easy/profiler.h"
#include "src/OriginalDateTime.h"
#include "settingsconfig.h"
//#define USING_ERASE_INFO



#define THREAT_STR ("threat")
#define NO_THREAT_STR ("no threat")

namespace gaeacomm {


#define DECLARE_VARIABLE(VARNAME)\
QString ConnectionGraph::m_##VARNAME=#VARNAME;
/////////////////////////////////////////////////////////////////////////////////////////////////////

DECLARE_VARIABLE(sns_bid_);
DECLARE_VARIABLE(sns_);
DECLARE_VARIABLE(edge_);
DECLARE_VARIABLE(sns_msig_);
DECLARE_VARIABLE(sns_b_m_to_a_);
DECLARE_VARIABLE(trt_);
DECLARE_VARIABLE(trt_id_);
DECLARE_VARIABLE(iff_agent_id_);
DECLARE_VARIABLE(trt_msig_);


//--/
const QString& ConnectionGraph::get_sensing_hash_bid_head()
{
    return m_sns_bid_;
}


//--/
const QString& ConnectionGraph::get_sensing_pattern_head()
{
    return m_sns_;
}

//--/
const QString& ConnectionGraph::get_edge_hash_head()
{
    return m_edge_;
}

//--/
const QString& ConnectionGraph::get_sensing_hash_field_modsig_head()
{
    return m_sns_msig_;
}

//--/
const QString& ConnectionGraph::get_sensing_hash_field_b_msig_to_a_head()
{
    return m_sns_b_m_to_a_;
}

//--/
const QString& ConnectionGraph::get_target_pattern_head()
{
    return m_trt_;
}

//--/
const QString& ConnectionGraph::get_target_hashkey_head()
{
    return m_trt_id_;
}

//--/
const QString& ConnectionGraph::get_iff_agent_hashkey_head()
{
    return m_iff_agent_id_;
}

//--/
const QString& ConnectionGraph::get_target_hash_field_modsig_head()
{
    return m_trt_msig_;
}







//--/
QString ConnectionGraph::get_sensing_hash_bid_head_key(const uint64_t &agentid)
{
    return get_sensing_hash_bid_head()+QString("%1").arg(agentid);
}

//--/
QString ConnectionGraph::get_edge_hash_head_key(const uint64_t &agentaid, const uint64_t &agentbid,bool isagentabSensor,bool isagentbbSensor,UINT8 frqusage)
{
   enum WAVE_PTY_USAGE_TYPE:uint8_t {

       WAVE_PTY_USAGE_UNDEFINED = 0x00,
       WAVE_PTY_USAGE_ECHOSENSE = 0x01,
       WAVE_PTY_USAGE_INTFERNCE = 0x02,
       WAVE_PTY_USAGE_SUPRESSOR = 0x03,
       WAVE_PTY_USAGE_LASERBURN = 0x04,
       WAVE_PTY_USAGE_VIBRATION = 0x05,
       WAVE_PTY_USAGE_MCRWVBURN = 0x06,
       WAVE_PTY_USAGE_SHOCKWAVE = 0x07,
       WAVE_PTY_USAGE_DETECTION = 0x08,
       WAVE_PTY_USAGE_EXPLOSION = 0x09,
       WAVE_PTY_USAGE_SPACEOVLP = 0xFD,
       WAVE_PTY_USAGE___COMM___ = 0xFE,
       WAVE_PTY_USAGE__INFRARED = 0xFF

   };

   QString frqusage_str;
   switch(frqusage)
   {
   case WAVE_PTY_USAGE_DETECTION:frqusage_str = "detection";break;
   case WAVE_PTY_USAGE___COMM___:frqusage_str = "comm";break;
   case WAVE_PTY_USAGE_ECHOSENSE:frqusage_str = "echosense";break;
   default:break;
   }

   return get_edge_hash_head()+QString("%1_%2_%3_%4").arg(agentaid).arg(agentbid).arg(isagentabSensor?1:0).arg(isagentbbSensor?1:0);

   //    return get_edge_hash_head()+QString("%1_%2_%3_%4_%5").arg(agentaid).arg(agentbid).arg(isagentabSensor?1:0).arg(isagentbbSensor?1:0).arg(frqusage_str);
}


//--/
QString ConnectionGraph::get_sensing_hash_field_modsig_key(const UINT64& id)
{
   return get_sensing_hash_field_modsig_head()+QString("%1").arg(id);
}
//--/
QString ConnectionGraph::get_sensing_hash_field_b_msig_to_a_key(const UINT64& bid,const UINT64& modsigid)
{
   return get_sensing_hash_field_b_msig_to_a_head()+QString("%1_%2").arg(bid).arg(modsigid);
}
//--/
QString ConnectionGraph::get_target_hashkey(const UINT64& id,const quint64 &_sensorCoreId,const quint64 &agent_bid,const QString &iffcode)
{
   return get_target_hashkey_head()+QString("%1_%2_%3_%4").arg(id).arg(_sensorCoreId).arg(agent_bid).arg(iffcode);
}
//--/
QString ConnectionGraph::get_iff_agent_hashkey(const QString &iffcode, const quint64 &agent_bid)
{
   return get_iff_agent_hashkey_head()+QString("%1_%2").arg(iffcode).arg(agent_bid);
}
//--/
QString ConnectionGraph::get_target_hash_field_modsig_key(const UINT64& id)
{
   return get_target_hash_field_modsig_head()+QString("%1").arg(id);
}
//--/
std::vector<double> ConnectionGraph::target_mean_location(const UINT64 & agentid,const QString& agent_iffcode, const QString& targetidstr, const QString& filterparam)
{
   EASY_FUNCTION(profiler::colors::Yellow)
   std::vector<double> location;
   location.resize(5);

   std::list<std::tuple<double, double, double, double, double>> _locattions;
#if 1
   //////////////////////////////////////////////////////////////////////////////////////////////////////
   // compute the mean location of target id
   //////////////////////////////////////////////////////////////////////

   QString target_patternkey = gaeacomm::ConnectionGraph::get_target_hashkey_head() + targetidstr + "_*_";
   if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
   {
       //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
       target_patternkey += QString("%1_%2").arg(QString::number(agentid)).arg(agent_iffcode);
   }
   else if(filterparam == "agentid")
   {
       //过滤非指定agent发现的
       target_patternkey += QString("%1_*").arg(QString::number(agentid));
   }
   else if(filterparam == "iffcode")
   {
       //过滤非指定agent 阵营发现的
       target_patternkey += QString("*_%1").arg(agent_iffcode);
   }
   else if(filterparam == "all")
   {
       //不做过滤
       target_patternkey += QString("*_*");
   }

   //bid 获取redis hashkey 的头 sns_bid_
   auto matchtargetid_str = RedisManager::getInstance().get_all_match_key(target_patternkey.toStdString());
   for(auto target_hash_key : matchtargetid_str)
   {
       std::unordered_map<QString,std::string> modsig_hashmap_val;
       RedisManager::getInstance().get_hash_map(target_hash_key, modsig_hashmap_val);

       for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
       {
           if(!modsigitor->second.empty())
           {
               if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
               {
                   gaeacomm::TargetInformationBase sc;
                   memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                   if(sc.bvalid_)
                   {
                       _locattions.push_back(std::make_tuple(sc.rt_target_lon_, sc.rt_target_lat_, sc.rt_target_hgt_, sc.rt_target_ref_, sc.rt_target_sim_timestamp));
                   }
               }
           }
       }
   }
#else
   //////////////////////////////////////////////////////////////////////////////////////////////////////
   // compute the mean location of target id
   //////////////////////////////////////////////////////////////////////
   //从 iffcode_agent_目标表中 首先获取符合  iffcode_agent_ 的信息
   QString patternkey = gaeacomm::ConnectionGraph::get_iff_agent_hashkey_head();
   if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
   {
       //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
       patternkey += QString("%1_%2").arg(agent_iffcode).arg(QString::number(agentid));
   }
   else if(filterparam == "agentid")
   {
       //过滤非指定agent发现的
       patternkey += QString("*_%1").arg(QString::number(agentid));
   }
   else if(filterparam == "iffcode")
   {
       //过滤非指定agent 阵营发现的
       patternkey += QString("%1_*").arg(agent_iffcode);
   }
   else if(filterparam == "all")
   {
       //不做过滤
       patternkey += QString("*_*");
   }
   //根据 iffcode_agent_ 获取 target信息
   std::unordered_map<QString,std::string> target_match_keys;
   auto match_hash_key_str = RedisManager::getInstance().get_all_match_key(patternkey.toStdString());
   for(auto match_hash_key : match_hash_key_str)
   {
       auto targhtpatternkey = gaeacomm::ConnectionGraph::get_target_hashkey_head().toStdString() + targetidstr.toStdString();

       std::unordered_map<QString,std::string> modsig_hashmap_val;
       modsig_hashmap_val = RedisManager::getInstance().get_hscan_match_key(match_hash_key, targhtpatternkey);
       for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
       {
           if(modsigitor->second == VAL_VALID)
           {
               target_match_keys.insert(std::make_pair(modsigitor->first, modsigitor->second));
           }
       }
   }
   //获取target 信息
   for(auto target_match_keys_itor = target_match_keys.begin(); target_match_keys_itor != target_match_keys.end(); target_match_keys_itor++)
   {
       auto &target_hash_key = target_match_keys_itor->first;

       std::unordered_map<QString,std::string> modsig_hashmap_val;
       RedisManager::getInstance().get_hash_map(target_hash_key.toStdString(), modsig_hashmap_val);

       for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
       {
           if(!modsigitor->second.empty())
           {
               if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
               {
                   gaeacomm::TargetInformationBase sc;
                   memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                   if(sc.bvalid_)
                   {
                       _locattions.push_back(std::make_tuple(sc.rt_target_lon_, sc.rt_target_lat_, sc.rt_target_hgt_, sc.rt_target_ref_, sc.rt_target_sim_timestamp));
                   }
               }
           }
       }
   }
#endif


   if(!_locattions.empty())
   {
       for(auto locationitem:_locattions)
       {
           location[0] += std::get<0>(locationitem);
           location[1] += std::get<1>(locationitem);
           location[2] += std::get<2>(locationitem);
           location[3] += std::get<3>(locationitem);
           location[4] += std::get<4>(locationitem);
       }
       location[0] = location[0] / _locattions.size();
       location[1] = location[1] / _locattions.size();
       location[2] = location[2] / _locattions.size();
       location[3] = location[3] / _locattions.size();
       location[4] = location[4] / _locattions.size();
   }
   //////////////////////////////////////////////////////////////////////////////////////////////////////
   return location;
}
//--/
std::unordered_map<QString, std::tuple<LocationInformationBase,std::unordered_set<UINT64>> > ConnectionGraph::get_all_target_handling_id_location(const UINT64 &agentid, const QString &agent_iffcode, const QString &filterparam)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    std::unordered_map<QString, std::tuple<LocationInformationBase,std::unordered_set<UINT64>>> ret;


#if 0
    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // compute the mean location of target id
    //////////////////////////////////////////////////////////////////////
    //bid 获取redis hashkey 的头 sns_bid_

    QString target_patternkey = gaeacomm::ConnectionGraph::get_target_hashkey_head() + "*_*_";
    if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
    {
        //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
        target_patternkey += QString("%1_%2").arg(QString::number(agentid)).arg(agent_iffcode);
    }
    else if(filterparam == "agentid")
    {
        //过滤非指定agent发现的
        target_patternkey += QString("%1_*").arg(QString::number(agentid));
    }
    else if(filterparam == "iffcode")
    {
        //过滤非指定agent 阵营发现的
        target_patternkey += QString("*_%1").arg(agent_iffcode);
    }
    else if(filterparam == "all")
    {
        //不做过滤
        target_patternkey += QString("*_*");
    }

    auto matchtargetid_str = RedisManager::getInstance().get_all_match_key(target_patternkey.toStdString());
    for(auto target_hash_key : matchtargetid_str)
    {
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(target_hash_key, modsig_hashmap_val);

        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        const quint64& target_index_ = sc.target_index_;
                        const quint64& handling_agnt_ids_hash_key = sc.handling_agnt_ids_hash_key;


                        QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index_, handling_agnt_ids_hash_key);

                        std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(LOCATION_STR);
                        std::string locationval;
                        if(RedisManager::getInstance().get_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
                                                                 _hash_field_handling_agnt_ids_hase_threat_status_key,
                                                                 locationval))
                        {
                            if(locationval.size() == sizeof(gaeacomm::LocationInformationBase))
                            {
                                gaeacomm::LocationInformationBase location;
                                memcpy(&location, locationval.c_str(),sizeof(gaeacomm::LocationInformationBase));
                                if(location.bvalid_)
                                {
                                    auto itor = ret.find(_hash_handling_agnt_ids_hash_key);
                                    if(itor  != ret.end())
                                    {
                                        std::tuple<LocationInformationBase,std::unordered_set<UINT64>> &info = itor->second;
                                        std::get<0>(info) = std::move(location);
                                        std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
                                        targetindexs.insert(target_index_);
                                    }
                                    else
                                    {
                                        std::unordered_set<UINT64> targetindexs;
                                        targetindexs.insert(target_index_);
                                        std::tuple<LocationInformationBase,std::unordered_set<UINT64>> info = std::make_tuple(std::move(location), std::move(targetindexs));
                                        ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, std::move(info)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
#else

    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // compute the mean location of target id
    QStringList retvaltmp;
    //////////////////////////////////////////////////////////////////////
    //从 iffcode_agent_目标表中 首先获取符合  iffcode_agent_ 的信息
    QString patternkey = gaeacomm::ConnectionGraph::get_iff_agent_hashkey_head();
    if(filterparam == "agentid_iffcode" || filterparam.isEmpty())
    {
        //过滤非指定agent发现的 或者 非本阵营发现的  【即指定agent 或者 agent阵营 发现的】
        patternkey += QString("%1_%2").arg(agent_iffcode).arg(QString::number(agentid));
    }
    else if(filterparam == "agentid")
    {
        //过滤非指定agent发现的
        patternkey += QString("*_%1").arg(QString::number(agentid));
    }
    else if(filterparam == "iffcode")
    {
        //过滤非指定agent 阵营发现的
        patternkey += QString("%1_*").arg(agent_iffcode);
    }
    else if(filterparam == "all")
    {
        //不做过滤
        patternkey += QString("*_*");
    }
    //根据 iffcode_agent_ 获取 target信息
    std::unordered_map<QString,std::string> target_match_keys;
    auto match_hash_key_str = RedisManager::getInstance().get_all_match_key(patternkey.toStdString());
    for(auto match_hash_key : match_hash_key_str)
    {
        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(match_hash_key, modsig_hashmap_val);
        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(modsigitor->second == VAL_VALID)
            {
                target_match_keys.insert(std::make_pair(modsigitor->first, modsigitor->second));
            }
        }
    }
    //获取target 信息
    for(auto target_match_keys_itor = target_match_keys.begin(); target_match_keys_itor != target_match_keys.end(); target_match_keys_itor++)
    {
        auto &target_hash_key = target_match_keys_itor->first;

        std::unordered_map<QString,std::string> modsig_hashmap_val;
        RedisManager::getInstance().get_hash_map(target_hash_key.toStdString(), modsig_hashmap_val);


        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(!modsigitor->second.empty())
            {
                if(modsigitor->second.size() == sizeof(gaeacomm::TargetInformationBase))
                {
                    gaeacomm::TargetInformationBase sc;
                    memcpy(&sc, modsigitor->second.c_str(),sizeof(gaeacomm::TargetInformationBase));
                    if(sc.bvalid_)
                    {
                        const quint64& target_index_ = sc.target_index_;
                        const quint64& handling_agnt_ids_hash_key = sc.handling_agnt_ids_hash_key;


                        QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index_, handling_agnt_ids_hash_key);

                        std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(LOCATION_STR);
                        std::string locationval;
                        if(RedisManager::getInstance().get_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
                                                                 _hash_field_handling_agnt_ids_hase_threat_status_key,
                                                                 locationval))
                        {
                            if(locationval.size() == sizeof(gaeacomm::LocationInformationBase))
                            {
                                gaeacomm::LocationInformationBase location;
                                memcpy(&location, locationval.c_str(),sizeof(gaeacomm::LocationInformationBase));
                                if(location.bvalid_)
                                {
                                    auto itor = ret.find(_hash_handling_agnt_ids_hash_key);
                                    if(itor  != ret.end())
                                    {
                                        std::tuple<LocationInformationBase,std::unordered_set<UINT64>> &info = itor->second;
                                        std::get<0>(info) = std::move(location);
                                        std::unordered_set<UINT64> &targetindexs = std::get<1>(info);
                                        targetindexs.insert(target_index_);
                                    }
                                    else
                                    {
                                        std::unordered_set<UINT64> targetindexs;
                                        targetindexs.insert(target_index_);
                                        std::tuple<LocationInformationBase,std::unordered_set<UINT64>> info = std::make_tuple(std::move(location), std::move(targetindexs));
                                        ret.insert(std::make_pair(_hash_handling_agnt_ids_hash_key, std::move(info)));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
#endif


    //////////////////////////////////////////////////////////////////////////////////////////////////////
    return ret;
}

bool ConnectionGraph::update_handing_id_key_threat_status(const QString &handing_id_key, bool bThreat)
{
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(THREAT_STATUS_STR);
    std::string old_threat_status;
    std::string threat_status = THREAT_STR;
    if(!bThreat)
    {
        threat_status = NO_THREAT_STR;
    }
    RedisManager::getInstance().set_hash(handing_id_key.toStdString(),
                                         _hash_field_handling_agnt_ids_hase_threat_status_key,
                                         threat_status);

    return true;
}
//--/
bool ConnectionGraph::update_handing_id_threat_status(const UINT64 &handing_id, const UINT64 &target_index, bool bThreat)
{
    QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index, handing_id);
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(THREAT_STATUS_STR);
    std::string old_threat_status;
    std::string threat_status = THREAT_STR;
    if(!bThreat)
    {
        threat_status = NO_THREAT_STR;
    }
    RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
                                         _hash_field_handling_agnt_ids_hase_threat_status_key,
                                         threat_status);

    return true;
}
//--/
std::optional<gaeacomm::E_THREAT_STATUS> ConnectionGraph::get_handing_id_key_threat_status(const QString &handing_id_key)
{
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(THREAT_STATUS_STR);
    std::string old_threat_status;
    if(RedisManager::getInstance().get_hash(handing_id_key.toStdString(),
                                             _hash_field_handling_agnt_ids_hase_threat_status_key,
                                             old_threat_status))
    {
        if(old_threat_status ==  THREAT_STR)
        {
            return gaeacomm::E_THREAT_STATUS_THREAT;
        }
        else if(old_threat_status ==  NO_THREAT_STR)
        {
            return gaeacomm::E_THREAT_STATUS_NOTHREAT;
        }
        else
        {
            return gaeacomm::E_THREAT_STATUS_UNKNOWN;
        }
    }
    return std::nullopt;
}
//--/
std::optional<gaeacomm::E_THREAT_STATUS> ConnectionGraph::get_handing_id_threat_status(const UINT64 &handing_id, const UINT64 &target_index)
{
    QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index, handing_id);
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(THREAT_STATUS_STR);
    std::string old_threat_status;
    if(RedisManager::getInstance().get_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
                                             _hash_field_handling_agnt_ids_hase_threat_status_key,
                                             old_threat_status))
    {
        if(old_threat_status ==  THREAT_STR)
        {
            return gaeacomm::E_THREAT_STATUS_THREAT;
        }
        else if(old_threat_status ==  NO_THREAT_STR)
        {
            return gaeacomm::E_THREAT_STATUS_NOTHREAT;
        }
        else
        {
            return gaeacomm::E_THREAT_STATUS_UNKNOWN;
        }
    }
    return std::nullopt;
}

//--/
std::optional<LocationInformationBase> ConnectionGraph::get_handing_id_location(const UINT64 &handing_id, const UINT64 &target_index)
{
    QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index, handing_id);
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(LOCATION_STR);
    std::string val;
    if(RedisManager::getInstance().get_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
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

std::optional<LocationInformationBase> ConnectionGraph::get_handing_id_key_location(const QString &handing_id_key)
{
    std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(LOCATION_STR);
    std::string val;
    if(RedisManager::getInstance().get_hash(handing_id_key.toStdString(),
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

bool ConnectionGraph::update_handing_agents(const QString &_hash_handling_agnt_ids_hash_key, const std::vector<quint64> &handling_agent_ids, bool bClearOld)
{
    std::string handing_hash_key = _hash_handling_agnt_ids_hash_key.toStdString();
    //根据获取到的 handling_agent_ids 的hashkey 得到对应所有的数组
    std::unordered_map<QString,std::string> _hashmap_val;
    RedisManager::getInstance().get_hash_map(handing_hash_key, _hashmap_val);

    if(_hashmap_val.empty())
    {
        return false;
    }
    //清空旧的
    for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
    {
        if(itor->first.startsWith(PLACEHOLDER_STR))
        {
            continue;
        }
        RedisManager::getInstance().set_hash(handing_hash_key,itor->first.toStdString(),itor->second,false);
    }

    //更新新的
    for(auto& hagntid: handling_agent_ids) {

        QString handagentidstr = QString::number(hagntid);
        RedisManager::getInstance().set_hashkey_binary(handing_hash_key,
                                                       handagentidstr.toStdString(),
                                                       (BYTE*)&hagntid,
                                                       sizeof(quint64));

        std::optional<LocationInformationBase> agentlocation = gaeacomm::ConnectionRedis::get_agent_location(hagntid);

        std::optional<LocationInformationBase> targetfusionidlocation = get_handing_id_key_location(QString::fromStdString(handing_hash_key));
        if(targetfusionidlocation.has_value() && agentlocation.has_value())
        {
            gaeacomm::ConnectionRedis::getInstance().update_ooda_content(handagentidstr,
                                                           QString::fromStdString(handing_hash_key),
                                                           gaeacomm::ConnectionRedis::get_d_handletarget(),
                                                           agentlocation.value().rt_target_lon_,
                                                           agentlocation.value().rt_target_lat_,
                                                           agentlocation.value().rt_target_hgt_,
                                                           agentlocation.value().rt_target_ref_,
                                                           agentlocation.value().rt_target_sim_timestamp,
                                                           targetfusionidlocation.value().rt_target_lon_,
                                                           targetfusionidlocation.value().rt_target_lat_,
                                                           targetfusionidlocation.value().rt_target_hgt_,
                                                           targetfusionidlocation.value().rt_target_ref_,
                                                           targetfusionidlocation.value().rt_target_sim_timestamp,
                                                           false);

        }
    }

    return true;
}

bool ConnectionGraph::get_handing_agents(const QString &_hash_handling_agnt_ids_hash_key, std::vector<quint64> &handling_agent_ids)
{
    handling_agent_ids.clear();
    std::string handing_hash_key = _hash_handling_agnt_ids_hash_key.toStdString();
    //根据获取到的 handling_agent_ids 的hashkey 得到对应所有的数组
    std::unordered_map<QString,std::string> _hashmap_val;
    RedisManager::getInstance().get_hash_map(handing_hash_key, _hashmap_val);

    if(_hashmap_val.empty())
    {
        return false;
    }
    for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
    {
        if(itor->first.startsWith(PLACEHOLDER_STR))
        {
            continue;
        }
        handling_agent_ids.push_back(itor->first.toULongLong());
    }

    return true;
}

std::optional<QString> ConnectionGraph::get_target_fusion_id(const UINT64 & agentid,const QString &targetidstr, const QString &agent_iffcode)
{
    QString fusion_id_str = "*";
    std::optional<std::string> fusion_id = gaeacomm::ConnectionRedis::get_iffcode_fusion_id(gaeacomm::ConnectionRedis::get_iffcode_head_key(agent_iffcode));
    if(fusion_id.has_value())
    {
        fusion_id_str = QString::fromStdString(fusion_id.value());
    }

    QString detect_handing_id_key_head = QString(AGENTDETECT_STR) +"_";
    QString targetfusionid = gaeacomm::ConnectionRedis::get_tgtfsn_id_() + targetidstr + "_"+fusion_id_str;
    //redis存储的targetid 为 trt_id_xxxxxxx【targetid】_xxxxxxx【sensorcluster id】_xxxxxxx【sensoid】_xxxxxxx【iffcode】
    QString target_patternkey = detect_handing_id_key_head + targetfusionid;

    std::unordered_map<QString,std::string> modsig_hashmap_val;
    modsig_hashmap_val = RedisManager::getInstance().get_hscan_match_key(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agentid).toStdString() ,
                                                                         target_patternkey.toStdString());
    for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
    {
        if(modsigitor->second == VAL_VALID)
        {
            return targetfusionid;
        }
    }
    return std::nullopt;
}

QJsonObject ConnectionGraph::SensingConnection_to_json(const SensingConnection &sc)
{
    QJsonObject aidinfo;

    aidinfo.insert("agnt_aid",QString::number(sc.agnt_aid_));
    aidinfo.insert("agnt_bid",QString::number(sc.agnt_bid_));
    aidinfo.insert("modsig",QString::number(sc.modsig_));
    aidinfo.insert("fldmd_id",QString::number(sc.fldmd_id_));
    aidinfo.insert("frq_mnv",sc.frq_mnv_);
    aidinfo.insert("frq_sdv",sc.frq_sdv_);
    aidinfo.insert("frq_dst",sc.frq_dst_);
    aidinfo.insert("frq_scl",sc.frq_scl_);
    aidinfo.insert("frq_usg",sc.frq_usg_);
    aidinfo.insert("pwr0_watts",sc.pwr0_watts_);
    aidinfo.insert("ppgt_mdl",(qint32)sc.ppgt_mdl_);
    aidinfo.insert("direction_pitch", sc.direction_pitch_);
    aidinfo.insert("direction_azimuth", sc.direction_azimuth_);
    aidinfo.insert("emgwpty", sc.emgwpty_);
    aidinfo.insert("sndwpty", sc.sndwpty_);
    aidinfo.insert("gaingraph", sc.gaingraph_);
    aidinfo.insert("wavesndrcv", sc.sndrcv_);
    aidinfo.insert("alon",sc.alon_);
    aidinfo.insert("alat",sc.alat_);
    aidinfo.insert("ahgt",sc.ahgt_);
    aidinfo.insert("aref",sc.aref_);
    aidinfo.insert("aphysical_timestamp",QString::number(sc.aphysical_timestamp));
    aidinfo.insert("aroll",sc.a_roll);
    aidinfo.insert("apitch",sc.a_pitch);
    aidinfo.insert("ayaw",sc.a_yaw);
    aidinfo.insert("aspeed",sc.a_speed);
    aidinfo.insert("asim_timestamp_",sc.asim_timestamp_);
    aidinfo.insert("blon",sc.blon_);
    aidinfo.insert("blat",sc.blat_);
    aidinfo.insert("bhgt",sc.bhgt_);
    aidinfo.insert("bref",sc.bref_);
    aidinfo.insert("bphysical_timestamp",QString::number(sc.bphysical_timestamp));
    aidinfo.insert("broll",sc.b_roll);
    aidinfo.insert("bpitch",sc.b_pitch);
    aidinfo.insert("byaw",sc.b_yaw);
    aidinfo.insert("bspeed",sc.b_speed);
    aidinfo.insert("bsim_timestamp_",sc.bsim_timestamp_);
    aidinfo.insert("distab",sc.distab_);
    aidinfo.insert("timestamp",QString::number(sc.timestamp_));
    aidinfo.insert("bvalid",sc.bvalid_ == (INT32)E_EVENT_MODE_REMOVE ? false:true);

    return aidinfo;
}

QJsonObject ConnectionGraph::TargetInformationBase_to_json(const TargetInformationBase &sc)
{
    QJsonObject modsighandle;
    modsighandle.insert("target_index", QString::number(sc.target_index_));
    modsighandle.insert("sensor_modsig_id", QString::number(sc.sensor_modsig_id_));
    modsighandle.insert("sensor_route_id", QString::number(sc.sensor_route_id_));
    modsighandle.insert("agent_bid", QString::number(sc.agent_bid));
    modsighandle.insert("rt_target_lon", sc.rt_target_lon_);
    modsighandle.insert("rt_target_lat", sc.rt_target_lat_);
    modsighandle.insert("rt_target_hgt", sc.rt_target_hgt_);
    modsighandle.insert("rt_target_ref", sc.rt_target_ref_);
    modsighandle.insert("rt_target_sim_timestamp", sc.rt_target_sim_timestamp);
    modsighandle.insert("lifespan_ms", sc.lifespan_ms_);
    modsighandle.insert("update_timestamp", QString::number(sc.update_timestamp_));
    modsighandle.insert("handling_agnt_ids_hash_key", QString::number(sc.handling_agnt_ids_hash_key));
    modsighandle.insert("bvalid", sc.bvalid_);
    return modsighandle;
}


ConnectionGraph::ConnectionGraph(QObject *parent)
    : QObject(nullptr)
{
}

ConnectionGraph::~ConnectionGraph()
{
}



bool operator==(const gaeacomm::SensingConnection& object1, const gaeacomm::SensingConnection& object2)
{
    if(&object1 == &object2)
    {
        return true;
    }
    if(object1.agnt_aid_ == object2.agnt_aid_ &&
        object1.agnt_bid_ == object2.agnt_bid_&&
        object1.modsig_ == object2.modsig_ &&
        object1.fldmd_id_ == object2.fldmd_id_ &&
        object1.frq_mnv_ == object2.frq_mnv_ &&
        object1.frq_sdv_ == object2.frq_sdv_ &&
        object1.frq_dst_ == object2.frq_dst_ &&
        object1.frq_scl_ == object2.frq_scl_ &&
        object1.frq_usg_ == object2.frq_usg_ &&
        fabs(object1.pwr0_watts_ - object2.pwr0_watts_) < EPSILON_7 &&
        object1.ppgt_mdl_ == object2.ppgt_mdl_ &&
        fabs(object1.direction_pitch_ - object2.direction_pitch_) < EPSILON_7 &&
        fabs(object1.direction_azimuth_ - object2.direction_azimuth_) < EPSILON_7 &&
        object1.emgwpty_ == object2.emgwpty_ &&
        object1.sndwpty_ == object2.sndwpty_ &&
        object1.gaingraph_ == object2.gaingraph_ &&
        object1.sndrcv_ == object2.sndrcv_ &&
        fabs(object1.alon_ - object2.alon_) < EPSILON_7 &&
        fabs(object1.alat_ - object2.alat_) < EPSILON_7 &&
        fabs(object1.ahgt_ - object2.ahgt_) < EPSILON_7 &&
        object1.aref_ == object2.aref_ &&
        fabs(object1.asim_timestamp_ - object2.asim_timestamp_) < EPSILON_7 &&
        fabs(object1.blon_ - object2.blon_) < EPSILON_7 &&
        fabs(object1.blat_ - object2.blat_) < EPSILON_7 &&
        fabs(object1.bhgt_ - object2.bhgt_) < EPSILON_7 &&
        object1.bref_ == object2.bref_ &&
        fabs(object1.bsim_timestamp_ - object2.bsim_timestamp_) < EPSILON_7 &&
        fabs(object1.distab_ - object2.distab_) < EPSILON_7 &&
        object1.timestamp_ == object2.timestamp_ &&
        object1.bvalid_ == object2.bvalid_)
    {
        return true;
    }
    return false;
}

//--/
void ConnectionGraph::updateSensingGraph(E_EVENT_MODE bValid,
                                         const quint64 &agntaid,
                                         const quint64 &agntbid,
                                         const quint64 &modsig,
                                         const quint16 &fldmdid,
                                         const qint32 &frq_mnv,
                                         const qint32 &frq_sdv,
                                         const quint8 &frq_dst,
                                         const quint8 &frq_scl,
                                         const quint8 &frq_usg,
                                         const double &pwr0_watts,
                                         const quint32 &ppgt_mdl,
                                         const double &direction_pitch,
                                         const double &direction_azimuth,
                                         const quint8 &emgwpty,
                                         const quint8 &sndwpty,
                                         const quint8 &gaingraph,
                                         const quint8 &sndrcv,
                                         const double &alon,
                                         const double &alat,
                                         const double &ahgt,
                                         const int &aref,
                                         const double &asim_timestamp,
                                         const double &blon,
                                         const double &blat,
                                         const double &bhgt,
                                         const int &bref,
                                         const double &bsim_timestamp,
                                         const double &distab,
                                         const quint64& timestamp)
{
   bool bUpdate = true;

    gaeacomm::SensingConnection _event_a_alpha_b{0,
        agntaid,
        agntbid,
        modsig,
        fldmdid,
        frq_mnv,
        frq_sdv,
        frq_dst,
        frq_scl,
        frq_usg,
        pwr0_watts,
        ppgt_mdl,
        direction_pitch,
        direction_azimuth,
        emgwpty,
        sndwpty,
        gaingraph,
        sndrcv,
        alon,
        alat,
        ahgt,
        aref,
        asim_timestamp,
        blon,
        blat,
        bhgt,
        bref,
        bsim_timestamp,
        distab,
        timestamp,
        (INT32)bValid
    };


   auto key_title = make_sensing_connection_key(agntbid, modsig, agntaid, frq_usg);
   {
       QMutexLocker locker(&m_sensingGraphData_mutex);
       auto itor = m_sensingGraphData.find(key_title);
       if(itor != m_sensingGraphData.end())
       {
           if(itor->second == _event_a_alpha_b)
           {
               bUpdate = false;
           }
           else
           {
               itor->second = std::move(_event_a_alpha_b);
           }
       }
       else
       {
           m_sensingGraphData.insert(std::make_pair(key_title, std::move(_event_a_alpha_b)));
	       }
	   }

	   if(bValid == E_EVENT_MODE_REMOVE)
	   {
	       std::cout << "[GAEA-841][outdomain_remove] graph_update_sensing"
	                 << " event_type=" << static_cast<int>(bValid)
	                 << " redis_update=" << (bUpdate ? 1 : 0)
	                 << " usage=" << static_cast<int>(frq_usg)
	                 << " sensor=" << agntaid
	                 << " entity=" << agntbid
	                 << " modsig=" << modsig
	                 << " field=" << fldmdid
	                 << " distance=" << distab
	                 << " sensor_sim=" << asim_timestamp
	                 << " entity_sim=" << bsim_timestamp
	                 << " wall_ms=" << timestamp
	                 << std::endl;
	   }

	   if(!bUpdate)
	   {
	       return;
   }
   //     if(agntaid == 224826586061196839 && agntbid == 224147497020559365)
   //    {

   //        std::cout.precision(17);
   //        std::cout<<" --------------get target location: lon "<<alon <<" lat "<<alat<<" hgt "<<ahgt<<" ref "<<aref<<" sim "<<asim_timestamp<<"\n";
   //    }
   QString b_hash_key = get_sensing_hash_bid_head_key(agntbid);
   QString b_hash_field_key = get_sensing_hash_field_modsig_key(modsig);

   QString b_hash_value = get_sensing_hash_field_b_msig_to_a_key(agntbid, modsig);

   QString &a_hash_key = b_hash_value;
   QString a_hash_field_key = QString::number(agntaid);

   auto updateDatatoRedis=[&]()
   {
       /////////////////////////////////////////////////////////////////////////////////////
       //根据指定bid / modsig  创建 bid_modsig对应关系 hashkey
       RedisManager::getInstance().set_hash(b_hash_key.toStdString(),
                                            b_hash_field_key.toStdString(),
                                            b_hash_value.toStdString());
       /////////////////////////////////////////////////////////////////////////////////////
       //根据指定bid / modsig  创建 bid_modsig对应关系 的hashkey ，hash的filed存储 aid ，value 存储数据，建立 bid_modsig-->aid的对应hash关系
       RedisManager::getInstance().set_hashkey_binary(a_hash_key.toStdString(),
                                                      a_hash_field_key.toStdString(),
                                                      (BYTE*)&m_sensingGraphData.at(key_title),
                                                      sizeof(gaeacomm::SensingConnection));
   };

   if(bValid == E_EVENT_MODE_REMOVE)
   {
       /////////////////////////////////////////////////////////////////////////////////////
       //根据指定bid / modsig  创建 bid_modsig对应关系 hashkey
       RedisManager::getInstance().set_hash(b_hash_key.toStdString(),
                                            b_hash_field_key.toStdString(),
                                            std::string(""), false);

       RedisManager::getInstance().set_hash(a_hash_key.toStdString(),
                                            a_hash_field_key.toStdString(),
                                            std::string(""),false);


       std::cout <<"clear sensing "<<b_hash_key.toStdString()<<" "<<b_hash_field_key.toStdString()<<" "<<a_hash_key.toStdString()<<" "<<a_hash_field_key.toStdString()<<std::endl;
   }
   else
   {
       updateDatatoRedis();
   }
}

//
void ConnectionGraph::purgeSensingGraph()
{
    RedisManager::getInstance().del(false,get_sensing_pattern_head().toStdString());
}

//--/
bool ConnectionGraph::getSensingConnectionHash(const quint64 &agntbid,
                                               const quint64 &modsig,
                                               const quint8 &usage,
                                               SensingConnectionHash &scs,
                                               SensingConnectionHash &scs_invalid)
{

    bool bret = false;
   scs.reset_sensing_connection_status();
   scs_invalid.clear();
   std::string  val;
   std::string hashkey = get_sensing_hash_bid_head_key(agntbid).toStdString();
   std::string  filedkey = get_sensing_hash_field_modsig_key(modsig).toStdString();
   /////////////////////////////////////////////////////////////////////////////////////
   //根据指定bid / modsig  获取 bid_modsig对应关系 hashkey
   RedisManager::getInstance().get_hash(hashkey, filedkey, val);
   /////////////////////////////////////////////////////////////////////////////////////
   //根据指定bid / modsig  获取到的 bid_modsig对应关系 hashkey， 获取 bid_modsig-->aids的对应hash关系
   std::unordered_map<QString,std::string> _hashmap_val;
   RedisManager::getInstance().get_hash_map(val, _hashmap_val);

   if(!_hashmap_val.empty())
   {
       bret = true;

       for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
       {
           gaeacomm::SensingConnection sc;
           if(itor->second.size() == sizeof(gaeacomm::SensingConnection))
           {
               memcpy(&sc, itor->second.c_str(),sizeof(gaeacomm::SensingConnection));
	           }
	           if(sc.frq_usg_ == usage)
	           {
	               if(sc.bvalid_ == (INT32)E_EVENT_MODE_REMOVE)
	               {
	                   std::cout << "[GAEA-841][outdomain_remove] graph_hash_remove_seen"
	                             << " query_bid=" << agntbid
	                             << " query_modsig=" << modsig
	                             << " usage=" << static_cast<int>(usage)
	                             << " sensor=" << sc.agnt_aid_
	                             << " entity=" << sc.agnt_bid_
	                             << " modsig=" << sc.modsig_
	                             << " field=" << sc.fldmd_id_
	                             << " distance=" << sc.distab_
	                             << " sensor_sim=" << sc.asim_timestamp_
	                             << " entity_sim=" << sc.bsim_timestamp_
	                             << " wall_ms=" << sc.timestamp_
	                             << std::endl;
	               }
	               scs.update_sensing_connection(std::move(sc));
	           }
	       }
	   }
	   auto invalids = scs.get_invalid_sensing_connections();
	   if(!invalids.empty())
	   {
	       std::cout << "[GAEA-841][outdomain_remove] graph_hash_invalid_emit"
	                 << " query_bid=" << agntbid
	                 << " query_modsig=" << modsig
	                 << " usage=" << static_cast<int>(usage)
	                 << " invalids=" << invalids.size()
	                 << std::endl;
	   }
	   scs_invalid.set_sensing_connections(std::move(invalids));
	    return bret;
}

bool operator==(const gaeacomm::TargetInformationBase& object1, const gaeacomm::TargetInformationBase& object2)
{
    if(&object1 == &object2)
    {
        return true;
    }
    if(object1.target_index_ == object2.target_index_ &&
        object1.sensor_modsig_id_ == object2.sensor_modsig_id_&&
        object1.sensor_route_id_ == object2.sensor_route_id_ &&
        object1.rt_target_lon_ == object2.rt_target_lon_ &&
        fabs(object1.rt_target_lon_ - object2.rt_target_lon_) < EPSILON_7 &&
        fabs(object1.rt_target_lat_ - object2.rt_target_lat_) < EPSILON_7 &&
        fabs(object1.rt_target_hgt_ - object2.rt_target_hgt_) < EPSILON_7 &&
        object1.rt_target_ref_ == object2.rt_target_ref_ &&
        fabs(object1.rt_target_sim_timestamp - object2.rt_target_sim_timestamp) < EPSILON_7 &&
        object1.handling_agnt_ids_hash_key == object2.handling_agnt_ids_hash_key &&
        object1.lifespan_ms_ == object2.lifespan_ms_ &&
        //        object1.update_timestamp_ == object2.update_timestamp_ &&
        object1.bvalid_ == object2.bvalid_)
    {
        return true;
    }
    return false;
}
//--/

void ConnectionGraph::updateTargetInfoList(const QString    &target_fusion_id,
                                           const quint64    &_sensorCoreId,
                                           const quint64    &target_index,
                                           const quint64    &sensor_modsig_id,
                                           const quint64    &sensor_route_id,
                                           const quint64    &agent_bid,
                                           const double     &rt_target_lon,
                                           const double     &rt_target_lat,
                                           const double     &rt_target_hgt,
                                           const int        &rt_target_ref,
                                           const double     &rt_target_sim_timestamp,
                                           const double     &rt_sense_lon,
                                           const double     &rt_sense_lat,
                                           const double     &rt_sense_hgt,
                                           const int        &rt_sense_ref,
                                           const double     &rt_sense_sim_timestamp,
                                           const int32_t    &lifespan_ms,
                                           const qint64     &update_timestamp,
                                           const bool       &bsensingvalid)
{

    // incoming target_fusion_id = tgtfsn_id_[Agent A Id]_[Sensor Fusion Unit Id]
    // extract the agent A Id and Sensor Fusion Unit Id
    QStringList target_fusion_id_parts = target_fusion_id.split("_");
    if (target_fusion_id_parts.size() != 4)
    {
        return;
    }
    auto fusion_id_str= target_fusion_id_parts[3];
    auto handling_agnt_ids_hash_key = fusion_id_str.toULongLong();

    gaeacomm::TargetInformationBase target_information_base_tmp{
        target_index,
        sensor_modsig_id,
        sensor_route_id,
        agent_bid,
        rt_target_lon,
        rt_target_lat,
        rt_target_hgt,
        rt_target_ref,
        rt_target_sim_timestamp,
        handling_agnt_ids_hash_key,
        lifespan_ms,
        update_timestamp,
        bsensingvalid
    };

    bool bUpdate = true;
    EVENT_KEY_TYPE key_title{target_index, handling_agnt_ids_hash_key, sensor_modsig_id};
    {
        QMutexLocker locker(&m_targetinformationData_mutex);
        auto itor = m_targetinformationData.find(key_title);
        if(itor != m_targetinformationData.end())
        {
            if(itor->second == target_information_base_tmp)
            {
                bUpdate = false;
            }
            else
            {
                itor->second = std::move(target_information_base_tmp);
            }
        }
        else
        {
            m_targetinformationData.insert(std::make_pair(key_title, std::move(target_information_base_tmp)));
        }
    }

    if(!bUpdate)
    {
        return;
    }

    //    std::cout.precision(17);
    //    std::cout<<" get target location: lon "<<rt_target_lon <<" lat "<<rt_target_lat<<" hgt "<<rt_target_hgt<<" ref "<<rt_target_ref<<" sim "<<rt_target_sim_timestamp<<std::endl;
    gaeacomm::TargetInformationBase &target_information_base = m_targetinformationData.at(key_title);

    std::string iffcode;

    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_iffcode_field_head_key(target_information_base.handling_agnt_ids_hash_key).toStdString(),
                                             gaeacomm::ConnectionRedis::get_iffcode_(),
                                             iffcode))
    {
    }
    QString iffcode_ = QString::fromStdString(iffcode);

    //redis存储的targetid 为 trt_id_xxxxxxx【targetid】_xxxxxxx【sensorcluster id】_xxxxxxx【sensoid 回波【雷达站】】_xxxxxxx【iffcode】
    QString _hash_key = get_target_hashkey(target_index, _sensorCoreId,agent_bid, iffcode_);
    QString _hash_field_key = get_target_hash_field_modsig_key(sensor_modsig_id);

    //    std::string existval;
    //    if(RedisManager::getInstance().get_hash(_hash_key.toStdString(),_hash_field_key.toStdString(),existval))
    //    {
    //        gaeacomm::TargetInformationBase sc;
    //        memcpy(&sc, existval.c_str(),sizeof(gaeacomm::TargetInformationBase));
    //        target_information_base.handling_agnt_ids_hash_key = sc.handling_agnt_ids_hash_key;
    //    }
    QString iff_agent_hash_key = get_iff_agent_hashkey(iffcode_, agent_bid);

    QString _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index, target_information_base.handling_agnt_ids_hash_key);
    std::string _hash_handling_agnt_ids_hash_key_ = _hash_handling_agnt_ids_hash_key.toStdString();
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////
    auto updateDatatoRedis=[&]()
    {
    ///////////////////////////////////////////////////////////////////////////////////// \ \
    //根据指定targetid / modsig  创建modsig 和多个 target_index 的对应关系
        RedisManager::getInstance().set_hashkey_binary(_hash_field_key.toStdString(),
                                                       _hash_key.toStdString(),
                                                       (BYTE*)&target_information_base,
                                                       sizeof(gaeacomm::TargetInformationBase));
        /////////////////////////////////////////////////////////////////////////////////////
        //根据指定targetid / modsig  创建target_index 和 多个modsig 的对应关系
        RedisManager::getInstance().set_hashkey_binary(_hash_key.toStdString(),
                                                       _hash_field_key.toStdString(),
                                                       (BYTE*)&target_information_base,
                                                       sizeof(gaeacomm::TargetInformationBase));
    /////////////////////////////////////////////////////////////////////////////////////

        // 根据指定targetid / modsig 生成的 hashkey创建  handling_agent_ids hash 关系
        std::string _hash_field_handling_agnt_ids_hase_key = std::string(PLACEHOLDER_STR);

        std::string _handlingAgentId = fusion_id_str.toStdString();

        RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key_,
                                             _hash_field_handling_agnt_ids_hase_key,
                                             _handlingAgentId);
        /////////////////////////////////////////////////////////////////////////////////////

        //建立【阵营——agent】——【target】 的对应关系
        RedisManager::getInstance().set_hash(iff_agent_hash_key.toStdString(),
                                             _hash_key.toStdString(),
                                             bsensingvalid ? VAL_VALID : VAL_INVALID);
        /////////////////////////////////////////////////////////////////////////////////////

        //建立【handing id】——【agent】 的对应关系
        RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key_,
                                             std::string(AGENTDETECT_STR) +"_"+ QString::number(agent_bid).toStdString(),
                                             bsensingvalid ? VAL_VALID : VAL_INVALID);
        /////////////////////////////////////////////////////////////////////////////////////

        //建立【agent】——【handing id】 的对应关系
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agent_bid).toStdString(),
                                             std::string(AGENTDETECT_STR) +"_"+ _hash_handling_agnt_ids_hash_key_,
                                             bsensingvalid ? VAL_VALID : VAL_INVALID);

        /////////////////////////////////////////////////////////////////////////////////////
        //建立【检查handing id 是否有效】 的对应关系
        auto val = RedisManager::getInstance().get_hscan_match_key(_hash_handling_agnt_ids_hash_key_,
                                                                   std::string(AGENTDETECT_STR) +"_*");

        auto true_itor = std::find_if(val.begin(),
                                      val.end(),[](const std::unordered_map<QString,std::string>::value_type &vt){
                                          return (vt.second == VAL_VALID) ? true : false;
                                      });

        RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key_,
                                             std::string(VALID_STR),
                                             (true_itor != val.end()) ? VAL_VALID: VAL_INVALID);



        /////////////////////////////////////////////////////////////////////////////////////
        //刷新【 handing id 】 的位置关系
        auto calc_dist=[](const double &lat1, const double &lon1, const double &lat2, const double &lon2)->double{
            double radLat1 = (lat1)* M_PI / 180.0;
            double radLat2 = (lat2)* M_PI / 180.0;
            double a = radLat1 - radLat2;
            double b = (lon1)* M_PI / 180.0 - (lon2)* M_PI / 180.0;
            double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
            s = s * (6371007.180918475L);
            s = round(s * 10000) / 10000;
            return s;
        };

        // 计算方位角函数
        auto calculateBearing=[](double lat1, double lon1, double lat2, double lon2)->double{
            double phi1 = (lat1)* M_PI / 180.0;
            double phi2 = (lat2)* M_PI / 180.0;
            double lambda1 = (lon1)* M_PI / 180.0;
            double lambda2 = (lon2)* M_PI / 180.0;

            double deltaLambda = lambda2 - lambda1;

            // 使用 atan2 计算反正切，并将结果转换为角度
            double y = sin(deltaLambda) * cos(phi2);
            double x = cos(phi1) * sin(phi2) - sin(phi1) * cos(phi2) * cos(deltaLambda);
            double bearing = atan2(y, x);

            // 将弧度转换为角度
            bearing = bearing * 180.0 / M_PI;

            // 将角度转换为0到360度的范围
            if (bearing < 0) {
                bearing += 360.0;
            }

            return bearing;
        };
        LocationInformationBase _locationinfo;
        std::vector<double> location = target_mean_location(agent_bid,iffcode_, QString::number(target_index));
        if(fabs(location[0] - 0.0) > EPSILON_7 &&
            fabs(location[1] - 0.0) > EPSILON_7 &&
            fabs(location[4] - 0.0) > EPSILON_7)
        {
            _locationinfo.rt_target_lon_ = location[0];
            _locationinfo.rt_target_lat_ = location[1];
            _locationinfo.rt_target_hgt_ = location[2];
            _locationinfo.rt_target_ref_ = location[3];
            _locationinfo.rt_target_sim_timestamp = location[4];
            _locationinfo.bvalid_ = true;
            _locationinfo.speed = 0.0;
            _locationinfo.roll = 0.0;
            _locationinfo.pitch = 0.0;
            _locationinfo.azimuth = 0.0;


            std::optional<LocationInformationBase> locationval = get_handing_id_location(target_information_base.handling_agnt_ids_hash_key, target_index);
            if(locationval.has_value())
            {
                double diff_time = _locationinfo.rt_target_sim_timestamp - locationval->rt_target_sim_timestamp;
                double _distance = calc_dist(_locationinfo.rt_target_lat_,
                                             _locationinfo.rt_target_lon_,
                                             locationval.value().rt_target_lat_,
                                             locationval.value().rt_target_lon_);

                if(fabs(diff_time - 0.0) > EPSILON_7)
                {
                    _locationinfo.speed  = _distance / diff_time;
                }

                _locationinfo.azimuth = calculateBearing(locationval.value().rt_target_lat_,
                                                         locationval.value().rt_target_lon_,
                                                         _locationinfo.rt_target_lat_,
                                                         _locationinfo.rt_target_lon_);
                //                std::cout.precision(17);
                //                std::cout<<"***********************\n";
                //                std::cout<<"_lat "<< rt_target_lat<<" _lon "<< rt_target_lon<<" sim_time "<<rt_target_sim_timestamp<<"\n";
                //                std::cout<<"_lat "<< _locationinfo.rt_target_lat_<<" _lon "<< _locationinfo.rt_target_lon_<<" sim_time "<<_locationinfo.rt_target_sim_timestamp<<"\n";
                //                std::cout<<"handing_location_lat "<< locationval.value().rt_target_lat_<<" handing_location_lon "<< locationval.value().rt_target_lon_<<" sim_time "<<locationval.value().rt_target_sim_timestamp<<"\n";
                //                std::cout<<"_speed "<< _locationinfo.speed<<"\n";
                //                std::cout<<"_azimuth "<< _locationinfo.azimuth<<"\n";
                //                std::cout<<"distance "<< _distance<<" diff_time "<<diff_time<<"\n";
                //                std::cout<<"***********************\n";

            }
            std::string _hash_field_handling_agnt_ids_hase_location_key = std::string(LOCATION_STR);

            RedisManager::getInstance().set_hashkey_binary(_hash_handling_agnt_ids_hash_key_,
                                                           _hash_field_handling_agnt_ids_hase_location_key,
                                                           (BYTE*)&_locationinfo,
                                                           sizeof(gaeacomm::LocationInformationBase));


            /////////////////////////////////////////////////////////////////////////////////////
            if(bsensingvalid)
            {
                gaeacomm::ConnectionRedis::getInstance().update_ooda_content(_hash_handling_agnt_ids_hash_key,
                                                                             QString::number(agent_bid),
                                                                             gaeacomm::ConnectionRedis::get_o1_senseby(),
                                                                             _locationinfo.rt_target_lon_,
                                                                             _locationinfo.rt_target_lat_,
                                                                             _locationinfo.rt_target_hgt_,
                                                                             _locationinfo.rt_target_ref_,
                                                                             _locationinfo.rt_target_sim_timestamp,
                                                                             rt_sense_lon,
                                                                             rt_sense_lat,
                                                                             rt_sense_hgt,
                                                                             rt_sense_ref,
                                                                             rt_sense_sim_timestamp);
            }
            else
            {
                gaeacomm::ConnectionRedis::getInstance().remove_ooda_content(_hash_handling_agnt_ids_hash_key,
                                                                             QString::number(agent_bid),
                                                                             gaeacomm::ConnectionRedis::get_o1_senseby());
            }
        }
        /////////////////////////////////////////////////////////////////////////////////////
        //刷新【 handing id 】 的威胁与否关系
        std::string _hash_field_handling_agnt_ids_hase_threat_status_key = std::string(THREAT_STATUS_STR);
        std::string old_threat_status;
        if(!RedisManager::getInstance().get_hash(_hash_handling_agnt_ids_hash_key_,
                                                  _hash_field_handling_agnt_ids_hase_threat_status_key,
                                                  old_threat_status))
        {
            //首先设置为unkown_+时间戳
            RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key.toStdString(),
                                                 _hash_field_handling_agnt_ids_hase_threat_status_key,
                                                 "unkown_"+QString::number(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()).toStdString());
        }
        else
        {
            QString val = QString::fromStdString(old_threat_status);
            if(val.startsWith("unkown_"))
            {
                UINT64 begin_timestamp = val.split("_").at(1).toULongLong();
                if(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs() - begin_timestamp > SettingsConfig::getInstance().iff_begin_timeinterval())
                {
                    update_handing_id_threat_status(target_information_base.handling_agnt_ids_hash_key, target_index, true);
                }
            }
        }


    };
    //////////////////////////////////////////////////////////////////////////////////////////////////////////////

    if(!bsensingvalid)
    {
        RedisManager::getInstance().set_hash(_hash_key.toStdString(),
                                             _hash_field_key.toStdString(),
                                             std::string(""),false);

        /////////////////////////////////////////////////////////////////////////////////////
        //根据指定targetid / modsig  创建modsig 和多个 target_index 的对应关系

        RedisManager::getInstance().set_hash(_hash_field_key.toStdString(),
                                             _hash_key.toStdString(),
                                             std::string(""),false);

        RedisManager::getInstance().set_hash(iff_agent_hash_key.toStdString(),
                                             _hash_field_key.toStdString(),
                                             "",false);

        RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key_,
                                             std::string(AGENTDETECT_STR) +"_"+ QString::number(agent_bid).toStdString(),
                                             "",false);

        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agent_bid).toStdString(),
                                             std::string(AGENTDETECT_STR) +"_"+ _hash_handling_agnt_ids_hash_key_,
                                             "",false);


        auto val = RedisManager::getInstance().get_hscan_match_key(_hash_handling_agnt_ids_hash_key_,
                                                                   std::string(AGENTDETECT_STR) +"_*");

        if(val.empty())
        {
            RedisManager::getInstance().set(_hash_handling_agnt_ids_hash_key.toStdString(), std::string(""), false);
        }
        std::cout <<"clear target updateTargetInfoList "<<_hash_key.toStdString()<<" "<<_hash_field_key.toStdString()<<" "<<_hash_handling_agnt_ids_hash_key.toStdString()<<std::endl;
    }
    else
    {
        updateDatatoRedis();
    }
}

//--/
void ConnectionGraph::purgeTargetInfoList()
{
    RedisManager::getInstance().del(false,get_target_pattern_head().toStdString());
}
//--/
void ConnectionGraph::updateTargetInfoMajorHandlingAgentIds(const quint64 &_sensorCoreId,
                                                            const quint64 &target_index,
                                                            const quint64 &sensor_modsig_id,
                                                            const quint64 &agent_bid,
                                                            const QString &iffcode,
                                                            const std::vector<quint64>&     handling_agent_ids)
{

   // 查找指定targetid / modsig 对应的 handling_agent_ids 的数组
   /////////////////////////////////////////////////////////////////////////////////////
   //首先查找指定targetid / modsig 对应的 handling_agent_ids 的hashkey
   QString _hash_key = get_target_hashkey(target_index,_sensorCoreId,agent_bid, iffcode);
   QString _hash_field_key = get_target_hash_field_modsig_key(sensor_modsig_id);

   std::string  val;
   RedisManager::getInstance().get_hash(_hash_key.toStdString(), _hash_field_key.toStdString(), val);

   QString _hash_handling_agnt_ids_hash_key;
   if(val.size() == sizeof(gaeacomm::TargetInformationBase))
   {
       gaeacomm::TargetInformationBase tarinfo;
       memcpy(&tarinfo, val.c_str(),sizeof(gaeacomm::TargetInformationBase));
       _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_index, tarinfo.handling_agnt_ids_hash_key);
   }

   /////////////////////////////////////////////////////////////////////////////////////

   //根据获取到的 handling_agent_ids 的hashkey 得到对应所有的数组
   std::unordered_map<QString,std::string> _hashmap_val;
   RedisManager::getInstance().get_hash_map(_hash_handling_agnt_ids_hash_key.toStdString(), _hashmap_val);

   if(_hashmap_val.empty())
   {
       return;
   }

   //清空旧的
   for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
   {
       if(itor->first.startsWith(PLACEHOLDER_STR))
       {
           continue;
       }
       RedisManager::getInstance().set_hash(_hash_handling_agnt_ids_hash_key.toStdString(),itor->first.toStdString(),itor->second,false);
   }

   //更新新的
   for(auto& hagntid: handling_agent_ids) {

       RedisManager::getInstance().set_hashkey_binary(_hash_handling_agnt_ids_hash_key.toStdString(),
                                                      QString::number(hagntid).toStdString(),
                                                      (BYTE*)&hagntid,
                                                      sizeof(quint64));
   }
}
//--/
void ConnectionGraph::getTargetInfoMajorHandlingAgentIds(const quint64 &_sensorCoreId,
                                                         const quint64 &target_index,
                                                         const quint64 &sensor_modsig_id,
                                                         const quint64 &agent_bid,
                                                         const QString &iffcode,
                                                         std::vector<quint64> &handling_agent_ids)
{
   // 查找指定targetid / modsig 对应的 handling_agent_ids 的数组
   /////////////////////////////////////////////////////////////////////////////////////
   //首先查找指定targetid / modsig 对应的 handling_agent_ids 的hashkey
   QString _hash_key = get_target_hashkey(target_index,_sensorCoreId,agent_bid, iffcode);
   QString _hash_field_key = get_target_hash_field_modsig_key(sensor_modsig_id);

   std::string  val;
   RedisManager::getInstance().get_hash(_hash_key.toStdString(), _hash_field_key.toStdString(), val);

   QString _hash_handling_agnt_ids_hash_key;
   if(val.size() == sizeof(gaeacomm::TargetInformationBase))
   {
       gaeacomm::TargetInformationBase tarinfo;
       memcpy(&tarinfo, val.c_str(),sizeof(gaeacomm::TargetInformationBase));
       _hash_handling_agnt_ids_hash_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(tarinfo.target_index_, tarinfo.handling_agnt_ids_hash_key);
   }

   /////////////////////////////////////////////////////////////////////////////////////

   //根据获取到的 handling_agent_ids 的hashkey 得到对应所有的数组
   std::unordered_map<QString,std::string> _hashmap_val;
   RedisManager::getInstance().get_hash_map(_hash_handling_agnt_ids_hash_key.toStdString(), _hashmap_val);

   if(_hashmap_val.empty())
   {
       return;
   }

   for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
   {
       if(itor->first.startsWith(PLACEHOLDER_STR))
       {
           continue;
       }

       quint64 _handlingAgentId;
       memcpy(&_handlingAgentId, itor->second.c_str(),sizeof(quint64));
       handling_agent_ids.push_back(_handlingAgentId);
   }
}
//--/
void ConnectionGraph::getTargetInfoTargetIndices(const quint64& sensor_modsig_id, std::vector<quint64> &target_indices)
{
   // 查找指定modsig 对应的 targetids 的数组
   QString _hash_field_key = get_target_hash_field_modsig_key(sensor_modsig_id);
   std::unordered_map<QString,std::string> _hashmap_val;
   RedisManager::getInstance().get_hash_map(_hash_field_key.toStdString(), _hashmap_val);

   if(_hashmap_val.empty())
   {
       return;
   }

   for(auto itor = _hashmap_val.begin(); itor != _hashmap_val.end(); itor++)
   {
       QString target_index_str = QString::fromStdString(itor->second);
       int head_size = QString("t_id_").size();
       QString target_index_ = target_index_str.mid(head_size, target_index_str.size() - head_size);
       target_indices.push_back(target_index_.toULongLong());
   }
}

CommConnection::CommConnection()
{

}

CommConnection::CommConnection(const std::string &aid,
                               const std::string &bid,
                               const std::string modsig,
                               double frqmean,
                               double frqvarn,
                               int frqdist,
                               double wavescale,
                               uint8_t frqusage,
                               uint8_t sndrcvtype)
    : id_(0)
    , commsndaid_(aid)
    , commrcvbid_(bid)
    , modsig_(modsig)
    , frqmean_(frqmean)
    , frqvarn_(frqvarn)
    , frqdist_(frqdist)
    , wavescale_(wavescale)
    , frqusage_(frqusage)
    , sndrcvtype_(sndrcvtype)
{

}


bool ConnectionGraph::is_freq_overlapping(const SensingConnection &sc1,
                                          const SensingConnection &sc2,
                                          double offset)
{
    if (offset < 0.001 || offset > 0.999) {
        offset = 0.5;
    }
    // use the scale to recover mean value and variance
    // scale value:
    // 0: 1.0
    // 1: 1k
    // 2: 1M
    // 3: 1G
    // 4: 1T
    // 5: 1P
    auto mean1 = sc1.frq_mnv_ * pow(10, sc1.frq_scl_ * 3);
    auto mean2 = sc2.frq_mnv_ * pow(10, sc2.frq_scl_ * 3);

    auto varn1 = sc1.frq_sdv_ * pow(10, sc1.frq_scl_ * 3);
    auto varn2 = sc2.frq_sdv_ * pow(10, sc2.frq_scl_ * 3);

    auto min1 = mean1 - varn1;
    auto max1 = mean1 + varn1;

    auto min2 = mean2 - varn2;
    auto max2 = mean2 + varn2;

    if (max1 < min2 || max2 < min1) {
        return false;
    }

    // if mean value then overlapped
    if (mean1 == mean2) {
        return true;
    }

    // if mean value is not overlapped, then signal variance should be considered
    // mean value located in 50% of the variance offset from the other mean value
    // then return overlapped
    if (mean1 < mean2) {
        if (mean1 + varn1 * offset >= mean2 - varn2 * offset) {
            return true;
        }
    } else {
        if (mean2 + varn2 * offset >= mean1 - varn1 * offset) {
            return true;
        }
    }

    return false;

}

bool ConnectionGraph::is_physics_overlapping(const tagPhysics &phc1, const tagPhysics &phc2)
{
    return true;
}

double ConnectionGraph::apply_propagation_model(const SensingConnection& sc,
                                                const double &pwr0_watts,
                                                const quint32 &ppgt_mdl)
{
    // use sensing connection values to compute the on-site power in watts
    return pwr0_watts;
}


TargetInformation::TargetInformation()
{

}

TargetInformation::TargetInformation(const quint64 &target_index,
                                     const quint64 &sensor_modsig_id,
                                     const quint64 &sensor_route_id,
                                     const double &rt_target_lon,
                                     const double &rt_target_lat,
                                     const double &rt_target_hgt,
                                     const int &rt_target_ref,
                                     const int32_t &lifespan_ms,
                                     const qint64 &update_timestamp,
                                     const bool &bvalid)
{
    targetinfo_base.target_index_ = target_index;
    targetinfo_base.sensor_modsig_id_ = sensor_modsig_id;
    targetinfo_base.sensor_route_id_ = sensor_route_id;
    targetinfo_base.rt_target_lon_ = rt_target_lon;
    targetinfo_base.rt_target_lat_ = rt_target_lat;
    targetinfo_base.rt_target_hgt_ = rt_target_hgt;
    targetinfo_base.rt_target_ref_ = rt_target_ref;
    targetinfo_base.handling_agnt_ids_hash_key = 0;
    targetinfo_base.lifespan_ms_ = lifespan_ms;
    targetinfo_base.update_timestamp_ = update_timestamp;
    targetinfo_base.bvalid_ = bvalid;
}

SensingConnectionHash::SensingConnectionHash()
{

}

void SensingConnectionHash::clear()
{
    this->scs.clear();
}

bool SensingConnectionHash::has_index(quint64 index)
{
    return this->scs.find(index) != this->scs.end() ? true : false;
}

void SensingConnectionHash::set_sensing_connections(std::unordered_map<quint64, std::tuple<SensingConnection, bool> > &&sensingconnections)
{
    this->scs = std::move(sensingconnections);
}

void SensingConnectionHash::reset_sensing_connection_status()
{
    for(auto itor = scs.begin(); itor != scs.end(); itor++)
    {
        std::get<1>(itor->second) = false;
    }
}

std::unordered_map<quint64, std::tuple<SensingConnection, bool> > SensingConnectionHash::get_invalid_sensing_connections()
{
    std::unordered_map<quint64, std::tuple<SensingConnection, bool> >  invalids;
    auto itor = scs.begin();
    while(itor != scs.end())
    {
        if(!std::get<1>(itor->second))
        {
            invalids.insert(std::make_pair(itor->first,std::move(itor->second)));
            itor = scs.erase(itor);
            continue;
        }
        itor++;
    }
    return invalids;
}

void SensingConnectionHash::clear_invalid_sensing_connections()
{
    auto itor = scs.begin();
    while(itor != scs.end())
    {
        if(!std::get<1>(itor->second))
        {
            itor = scs.erase(itor);
            continue;
        }
        itor++;
    }
}

void SensingConnectionHash::update_sensing_connection(SensingConnection &&sc)
{
    const bool bValid = sc.bvalid_ == (INT32)E_EVENT_MODE_ADD || sc.bvalid_ == (INT32)E_EVENT_MODE_UPDATE;
    if (this->scs.find(sc.agnt_aid_) == this->scs.end())
    {
        this->scs.insert(std::make_pair(sc.agnt_aid_, std::make_tuple(std::move(sc), bValid)));
    }
    else
    {
        //存在时 根据是否是新增/更新/移除 状态设置有效性
        std::get<0>(this->scs[sc.agnt_aid_]) = std::move(sc);
        std::get<1>(this->scs[sc.agnt_aid_]) = bValid;
    }
}

void SensingConnectionHash::clear_sensing_connection(const quint64& agnt_aid_)
{
    auto _scs_itor = this->scs.find(agnt_aid_);
    if (_scs_itor != this->scs.end())
    {
        this->scs.erase(_scs_itor);
    }
}

SensingConnection* SensingConnectionHash::get_sensing_connection(quint64 index)
{
    if (this->scs.find(index) == this->scs.end()) {
        return nullptr;
    }
    return &(std::get<0>(this->scs[index]));
}

QList<quint64> SensingConnectionHash::indices()
{
    QList<quint64> indices_list;
    for(auto itor = this->scs.begin(); itor != this->scs.end(); itor++)
    {
        indices_list.push_back(itor->first);
    }
    return indices_list;
}

bool TargetInformationHash::has_target(quint64 target_id, quint64 modsigid)
{
    return this->targets_.contains(qMakePair(target_id, modsigid));
}

TargetInformation *TargetInformationHash::checkout_targetinfo(quint64 target_id, quint64 modsigid)
{
    auto pairkey = qMakePair(target_id, modsigid);
    if (!this->targets_.contains(pairkey)) {
        this->targets_.insert(pairkey, TargetInformation());
    }
    return &(this->targets_[pairkey]);
}
}
