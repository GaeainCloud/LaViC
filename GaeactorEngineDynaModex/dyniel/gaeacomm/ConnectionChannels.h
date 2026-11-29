#ifndef CONNECTIONCHANNELS_H
#define CONNECTIONCHANNELS_H

#include <QObject>
#include "gaeacomm_export_global.h"

#include "head_define.h"

#include "CommChannel.h"
#include "ConnectionGraph.h"
#include "src/OriginalDateTime.h"
#include "redismanager.h"
#include "settingsconfig.h"
#include "AosKernelCommon.h"
#include <QCoreApplication>
#include <functional>

#define USING_TRANS_BY_ECAL

#define USING_PROTO_ARRAY

//#define USING_ECAL_SUB_WITH_ECAL_PUB

#define ECAL_CHANNEL_UPDATESENSINGGRAPH_STR ("chl_sensingconnections")
#define ECAL_CHANNEL_UPDATETARGETINFO_STR ("chl_targetinfos")
#define ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR ("chl_targethanding_content")
#define ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR ("chl_targethanding_threatstatus")
#define ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR ("chl_targethanding_agentDetect")
#define ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR ("chl_targethanding_followagent")
#define ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR ("chl_targethanding_cognitiveplugin")
#define ECAL_CHANNEL_UPDATEEDGE_STR ("chl_edge")

#define ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR ("chl_agent_content")
#define ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR ("chl_agent_location")

#define ECAL_CHANNEL_UPDATE_SIMPARAMS_STR ("chl_simparams")
#define ECAL_CHANNEL_UPDATE_IFFCODE_STR ("chl_iffcode")


#define ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR ("gaeactorhub_sets_changed")
#define ECAL_CHANNEL_SENSORCLUSTERSERVICE_SETS_CHANGED_STR ("sensorclusterservice_sets_changed")
#define ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR ("gaeactorhub_agent_sensing_changed")
#define ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR ("gaector_process_status_changed")
#define ECAL_CHANNEL_GAEACTORHUB_COMM_SEND_STR ("gaectorhub_comm_send")
#define ECAL_CHANNEL_GAEACTORHUB_COMM_RECIVE_STR ("gaectorhub_comm_recive")
#define ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR ("gaeactorhub_agent_changed")

#define ECAL_CHANNEL_DOCTRINECLUSTERSERVICE_SETS_CHANGED_STR ("doctrineclusterservice_sets_changed")
#define ECAL_CHANNEL_COMMPHYSICALLAYERSERVICE_SETS_CHANGED_STR ("commphysicallayerservice_sets_changed")
#define ECAL_CHANNEL_COMMCLUSTERSERVICE_SETS_CHANGED_STR ("commclusterservice_sets_changed")


#define ECAL_CHANNEL_COGNITIVECLUSTERSERVICE_SETS_CHANGED_STR ("cognitiveclusterservice_sets_changed")
#define GAEACTOR_HUB_TO_COMMCLUSTERSVICE_TOPIC ("channel_comm_stack_send_to_commclusterservice_topic")
#define COMMCLUSTERSVICE_TO_GAEACTOR_HUB_TOPIC ("channel_commclusterservice_to_comm_stack_recv_topic")

#define ECAL_CHANNEL_MPAR_MOTION_UPDATE_STR ("mpar_motion_update")

#define ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR ("publish_custom_info")

#define ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR ("publish_custom_cmd_info")


#define DECLARE_SYNC_VARIABLE(VARTYPE, VARNAME)\
QReadWriteLock  m_##VARNAME##_mutex;\
    VARTYPE m_##VARNAME;\
    UINT64 m_##VARNAME##_sync_pack_index;



//#define USING_CONCURRENT_HASH_MAP_EX

namespace msg {
namespace ProcessTransInfo {
class msg_SensingConnection_array;
class msg_TargetInformationBase_array;
class msg_EdgeInformation_array;
class msg_TargetHandingInformation_content_array;
class msg_TargetHandingInformation_threatstatus_array;
class msg_TargetHandingInformation_agentdetct_array;
class msg_TargetHandingInformation_followagent_array;
class msg_TargetHandingInformation_cognitiveplugin_array;
class msg_AgentInfo_array;
class msg_AgentLocation_array;
class msg_SensingConnection;
class msg_TargetInformationBase;
class msg_EdgeInformation;
class msg_TargetHandingInformation_content;
class msg_TargetHandingInformation_threatstatus;
class msg_SensingConnection;
class msg_TargetHandingInformation_agentdetct;
class msg_TargetHandingInformation_followagent;
class msg_TargetHandingInformation_cognitiveplugin;
class msg_AgentInfo;
class msg_AgentLocation;
class msg_SimParams;
class msg_Iffcode;
};
};

typedef struct tagEdgeKEY
{
    UINT64 n1;
    UINT64 n2;
    UINT64 modsig;
    bool bpositive;
    UINT8 usage;
}EDGE_KEY;

namespace std {
template<> struct hash<EDGE_KEY> {
    size_t operator()(const EDGE_KEY& p)const {
        return hash<UINT64>()(p.n1) ^ \
               hash<UINT64>()(p.n2) ^ \
               hash<UINT64>()(p.modsig) ^ \
               hash<bool>()(p.bpositive) ^ \
               hash<UINT8>()(p.usage) ;
    }
};
template <>
struct equal_to<EDGE_KEY> {
    bool operator()(const EDGE_KEY& left, const EDGE_KEY& right) const {
        return ((left.n1 == right.n1) && (left.n2 == right.n2) && (left.modsig == right.modsig) && (left.bpositive == right.bpositive) && (left.usage == right.usage));
    }
};
};

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct tagTargetKEY
{
    UINT64     target_index;
    UINT64     sensor_modsig_id;
    UINT64     sensor_core_id;
    UINT64     agent_bid;
    std::string iffcode;
}TARGET_KEY;

namespace std {
template<> struct hash<TARGET_KEY> {
    size_t operator()(const TARGET_KEY& p)const {
        return hash<UINT64>()(p.target_index) ^ \
               hash<UINT64>()(p.sensor_modsig_id) ^ \
               hash<UINT64>()(p.sensor_core_id) ^ \
               hash<UINT64>()(p.agent_bid) ^ \
               hash<std::string>()(p.iffcode) ;
    }
};
template <>
struct equal_to<TARGET_KEY> {
    bool operator()(const TARGET_KEY& left, const TARGET_KEY& right) const {
        return ((left.target_index == right.target_index) &&
                (left.sensor_modsig_id == right.sensor_modsig_id) &&
                (left.sensor_core_id == right.sensor_core_id) &&
                (left.agent_bid == right.agent_bid) &&
                (left.iffcode == right.iffcode));
    }
};
};
///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef struct tagTargetHandingKEY
{
    UINT64     target_index;
    UINT64     fusion_id;
}TARGETHANDING_KEY;

namespace std {
template<> struct hash<TARGETHANDING_KEY> {
    size_t operator()(const TARGETHANDING_KEY& p)const {
        return hash<UINT64>()(p.target_index) ^ \
               hash<UINT64>()(p.fusion_id)  ;
    }
};
template <>
struct equal_to<TARGETHANDING_KEY> {
    bool operator()(const TARGETHANDING_KEY& left, const TARGETHANDING_KEY& right) const {
        return ((left.target_index == right.target_index) &&
                (left.fusion_id == right.fusion_id));
    }
};
};

typedef std::unordered_map<gaeacomm::SensingConnectionKey,
                           gaeacomm::SensingConnection,
                           gaeacomm::SensingConnectionKeyHash> AGENTA_SENSINGCONNCTIONS;
typedef std::unordered_map<UINT64, AGENTA_SENSINGCONNCTIONS> MODSIG_AGENTA_SENSINGCONNCTIONS;
typedef std::unordered_map<UINT64, MODSIG_AGENTA_SENSINGCONNCTIONS> AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS;

typedef std::unordered_map<UINT64, std::unordered_map<UINT64,gaeacomm::TargetInformationBase>> TARGETHANDING_INFOOMATION;

enum E_TRANS_MSG_TYPE:UINT64
{
    E_TRANS_MSG_TYPE_NULL,
    E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH = 0x01,
    E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE = 0x02,

    E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH = 0x04,
    E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE = 0x08,

    E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH = 0x10,
    E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE = 0x20,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH = 0x40,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE = 0x80,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_PUBLISH = 0x100,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE = 0x200,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH = 0x400,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE = 0x800,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH = 0x1000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE = 0x2000,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH = 0x4000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE = 0x8000,

    E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH = 0x10000,
    E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE = 0x20000,

    E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH = 0x40000,
    E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE = 0x80000,


    E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH = 0x100000,
    E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE = 0x200000,

    E_TRANS_MSG_TYPE_IFFCODE_PUBLISH = 0x400000,
    E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE = 0x800000,

    E_TRANS_MSG_TYPE_MPARMOTION_PUBLISH = 0x4000000,
    E_TRANS_MSG_TYPE_MPARMOTION_SUBSCRIBE = 0x8000000,

#if 0
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB_MANAGER = 0x10000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_GAEACTOR_HUB_MANAGER = 0x20000,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH_BY_GAEACTOR_HUB = 0x40000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE_BY_GAEACTOR_HUB = 0x80000,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_SENSORSERVICE = 0x100000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_SENSORSERVICE = 0x200000,

    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH_BY_GAEACTOR_HUB = 0x400000,
    E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE_BY_GAEACTOR_HUB = 0x800000
#endif
};

enum E_AGENT_CONTENT_TYPE
{
    E_AGENT_CONTENT_TYPE_IFFCODE,
    E_AGENT_CONTENT_TYPE_MODSIGINFO_ADD,
    E_AGENT_CONTENT_TYPE_MODSIGINFO_REMOVE,
    E_AGENT_CONTENT_TYPE_MODSIGFIELDINFO_ADD,
    E_AGENT_CONTENT_TYPE_MODSIGFIELDINFO_REMOVE,
    E_AGENT_CONTENT_TYPE_PATTERNDATA,
    E_AGENT_CONTENT_TYPE_AGENTDATA,
    E_AGENT_CONTENT_TYPE_CHILDDATA,
    E_AGENT_CONTENT_TYPE_PARENTDATA,
    E_AGENT_CONTENT_TYPE_COMMSTACKCONFIG,

};


enum E_IFFCODE_CONTENT_TYPE
{
    E_IFFCODE_CONTENT_TYPE_FUSION_ID,
    E_IFFCODE_CONTENT_TYPE_AGENT_ADD,
    E_IFFCODE_CONTENT_TYPE_AGENT_REMOVE

};

namespace gaeacomm {
#pragma pack(1)
struct TargetInformationBase_ex {
    quint64     id;
    quint64     target_index_;
    quint64     sensor_modsig_id_;
    quint64     sensor_route_id_;
    quint64     sensor_core_id_;
    quint64     agent_bid;
    double      rt_target_lon_;
    double      rt_target_lat_;
    double      rt_target_hgt_;
    int         rt_target_ref_;
    double      rt_target_sim_timestamp;
    quint64     handling_agnt_ids_hash_key;
    int32_t     lifespan_ms_;
    qint64      update_timestamp_;
    bool        bvalid_;
    std::string iffcode;
};


struct TargetHandingInformationBase_content {
    quint64                     id;
    bool                        bvalid_;
    quint64                     handling_agnt_ids_hash_key;
    UINT64                      targetindex;
    double                      rt_target_lon_;
    double                      rt_target_lat_;
    double                      rt_target_hgt_;
    int                         rt_target_ref_;
    double                      rt_target_sim_timestamp;
    double                      speed;
    double                      roll;
    double                      pitch;
    double                      azimuth;
    bool                        blocationvalid_;
    bool                        location_type;
};

struct TargetHandingInformationBase_threatstatus {
    quint64                     id;
    bool                        bvalid_;
    quint64                     handling_agnt_ids_hash_key;
    UINT64                      targetindex;

    std::string                 threatstatus;
    UINT64                      threat_begin_timestamp;
    bool                        threatstatus_type;
};

struct TargetHandingInformationBase_agentdetect {
    quint64                     id;
    bool                        bvalid_;
    quint64                     handling_agnt_ids_hash_key;
    UINT64                      targetindex;

    UINT64                      agentdetect;
    std::string                 agentdetectiffcode;
    bool                        agentdetect_type;
};

struct TargetHandingInformationBase_followagent {
    quint64                     id;
    bool                        bvalid_;
    quint64                     handling_agnt_ids_hash_key;
    UINT64                      targetindex;

    UINT64                      followagentid;
    bool                        followagentid_type;
};



struct TargetHandingInformationBase_cognitiveplugin {
    quint64                     id;
    bool                        bvalid_;
    quint64                     handling_agnt_ids_hash_key;
    UINT64                      targetindex;

    std::string                 cognitivepluginname;
    std::string                 cognitivepluginreason;
    bool                        cognitiveplugin_type;
};


struct AgentInfo_item{
    quint64                     agntid_;
    UINT32                      datatype;
    std::string                 datakey;
    std::string                 datacontent;
};


struct AgentLocation_item{
    UINT64 agntid_;
    double rt_target_lon_;
    double rt_target_lat_;
    double rt_target_hgt_;
    INT32 rt_target_ref_;
    double rt_target_sim_timestamp;
    double speed;
    double roll;
    double pitch;
    double azimuth;
    bool   blocationvalid_;
};


struct EdgeInformation{
    quint64 id;
    quint64 n1;
    quint64 n2;
    bool bpositive;
    bool n1status;
    bool n2status;
    quint64 tmplmodsig;
    quint64 modsig_id;
    double snr;
    double sinr;
    UINT8 frqusage;
    std::string b_iffcode;
    std::string a_iffcode;
    std::string b_clustercodes;
    std::string a_clustercodes;
    double bandwidth;
    double transfreqhzbtmp;
    std::string vardefs;
    std::string varpools;
    bool bvalid;
};


#pragma pack()

struct targethandinghandleinfo{
    bool bvalid;
    std::tuple<LocationInformationBase, bool> location;
    std::tuple<std::string, UINT64, bool> threatstatus;
    std::unordered_map<UINT64, std::tuple<std::string, bool>> agentdetects;
    std::unordered_map<UINT64, bool> followagents;
    std::unordered_map<std::string, std::tuple<std::string, bool>> cognitiveplugins;
    targethandinghandleinfo();
};


struct agentinfo{
    //    LocationInformationBase location;
    std::string iffcode;
    std::string patterndata;
    std::string agentdata;
    std::string commstackconfig;
    std::unordered_map<UINT64,std::string> m_childs;
    std::unordered_map<UINT64,std::string> m_parents;

    std::unordered_map<std::string, std::tuple<std::string, bool>> modsig_infos;
    std::unordered_map<std::string,std::string> modsig_field_infos;
};
struct simparam{
    double step_speed;
    double step_dt;
    INT32 step_interval;
    double step_freq;
    INT32 one_second_sim_step_second;
    UINT64 utc_timestamp_begin;
    UINT64 utc_timestamp_cur;
    double physics_timestamp;
    double sim_timestamp;
};

struct iffcodeinfo{
    UINT64 fusion_id;
    std::unordered_map<UINT64,bool> iff_agents;
};



typedef std::unordered_map<TARGETHANDING_KEY, gaeacomm::targethandinghandleinfo> TARGETHANDING_INFOS;

typedef std::unordered_map<EDGE_KEY, gaeacomm::EdgeInformation> EDGE_INFOS;
#ifndef USING_CONCURRENT_HASH_MAP_EX

typedef std::unordered_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex> TARGET_INFOS;

typedef std::unordered_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>> TARGET_INFOS_SEARCH_TARGETINDEX_BID_IFFCODE;
typedef std::unordered_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>> TARGET_INFOS_KEY_SEARCH_BID_IFFCODE;
typedef std::unordered_map<TARGET_KEY, std::set<gaeacomm::TargetInformationBase_ex*>> TARGET_INFOS_KEY_SEARCH_TARGETINDEX_MODSIG;
typedef std::unordered_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>> TARGET_INFOS_KEY_SEARCH_TARGETINDEX;
typedef std::unordered_map<UINT64, std::set<gaeacomm::TargetInformationBase_ex*>> TARGET_INFOS_KEY_SEARCH_MODSIG;
#endif
class GAEACOMM_EXPORT ConnectionChannels : public QObject
{
    Q_OBJECT
public:
    using targetinfo_remove_callback = std::function<void(const gaeacomm::TargetInformationBase_ex&)>;

    explicit ConnectionChannels(QObject *parent = nullptr);

    ~ConnectionChannels();

    void initTransChannel(const UINT64& channelmask);
    void set_targetinfo_remove_callback(targetinfo_remove_callback callback);

    void resetdb();
    void cleardb();

    template <typename T>
    void appendStructPublishChannel(const E_TRANS_MSG_TYPE& channelmask_,const char* topicname)
    {
        if(m_publishes.find(channelmask_) == m_publishes.end())
        {
            auto channel = new CommChannelStructPublish<T>(topicname);
            m_publishes.insert(std::make_pair(channelmask_, channel));
        }
    }

    template <typename T>
    void appendProtoPublishChannel(const E_TRANS_MSG_TYPE& channelmask_,const char* topicname)
    {
        if(m_publishes.find(channelmask_) == m_publishes.end())
        {
            auto channel = new CommChannelProtoPublish<T>(topicname);
            m_publishes.insert(std::make_pair(channelmask_, channel));
        }
    }
    void removePublishChannel(const E_TRANS_MSG_TYPE& channelmask_,const char* topicname)
    {
        auto itor = m_publishes.find(channelmask_);
        if(itor != m_publishes.end())
        {
            if(itor->second)
            {
                delete itor->second;
            }
            m_publishes.erase(itor);
        }
    }


    template <typename T>
    void appendStructSubscribeChannel(const E_TRANS_MSG_TYPE& channelmask_, const char* topicname, std::function<void (const COMM_CHANNEL_INFO &, const T*)> && struct_data_callback)
    {
        if(m_subscribes.find(channelmask_) == m_subscribes.end())
        {
            auto channel = new CommChannelStructSubscribe<T>(topicname);
            channel->set_struct_data_callback(std::move(struct_data_callback));
            m_subscribes.insert(std::make_pair(channelmask_, channel));
        }
    }

    template <typename T>
    void appendProtoSubscribeChannel(const E_TRANS_MSG_TYPE& channelmask_,const char* topicname, std::function<void (const COMM_CHANNEL_INFO &, const T*)> && struct_data_callback)
    {
        if(m_subscribes.find(channelmask_) == m_subscribes.end())
        {
            auto channel = new CommChannelProtoSubscribe<T>(topicname);
            channel->set_proto_data_callback(std::move(struct_data_callback));
            m_subscribes.insert(std::make_pair(channelmask_, channel));
        }
    }

    void removeSubscribeChannel(const E_TRANS_MSG_TYPE& channelmask_, const char* topicname)
    {
        auto itor = m_subscribes.find(channelmask_);
        if(itor != m_subscribes.end())
        {
            if(itor->second)
            {
                delete itor->second;
            }
            m_subscribes.erase(itor);
        }
    }

    void trigger_publish_proto_array_channel(const UINT64& _channelmask);

    void publish_proto_array_channel(const UINT64& _channelmask,bool bClear = true);
    void reset_proto_array_channel(const UINT64& _channelmask);
    //////////////////////////////////////////////////////////////////////////////
    //publish
    void publish_updateSensingGraph(E_EVENT_MODE bValid,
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
                                    const uint64_t &aphysical_timestamp,
                                    const double &a_roll,
                                    const double &a_pitch,
                                    const double &a_yaw,
                                    const double &a_speed,
                                    const double &asim_timestamp,
                                    const double &blon,
                                    const double &blat,
                                    const double &bhgt,
                                    const int &bref,
                                    const uint64_t &bphysical_timestamp,
                                    const double &b_roll,
                                    const double &b_pitch,
                                    const double &b_yaw,
                                    const double &b_speed,
                                    const double &bsim_timestamp,
                                    const double &distab,
                                    const quint64& timestamp, bool bInArraySend = true);

    void publish_updateTargetInfoList(const QString &target_fusion_id,
                                      const quint64 &_sensorCoreId,
                                      const quint64 &target_index,
                                      const quint64 &sensor_modsig_id,
                                      const quint64 &sensor_route_id,
                                      const quint64 &agent_bid,
                                      const double  &rt_target_lon,
                                      const double  &rt_target_lat,
                                      const double  &rt_target_hgt,
                                      const int     &rt_target_ref,
                                      const double  &rt_target_sim_timestamp,
                                      const double  &rt_sense_lon,
                                      const double  &rt_sense_lat,
                                      const double  &rt_sense_hgt,
                                      const int     &rt_sense_ref,
                                      const double  &rt_sense_sim_timestamp,
                                      const int32_t &lifespan_ms,
                                      const qint64  &update_timestamp,
                                      const bool    &bsensingvalid,bool bInArraySend = true);



    void publish_updateEdgeInfoList(const quint64 &n1,
                                    const quint64 &n2,
                                    const quint64 &tmplmodsig,
                                    const quint64 &modsig_id,
                                    const double  &snr,
                                    const double  &sinr,
                                    const UINT8  &frqusage,
                                    const std::string &b_iffcode,
                                    const std::string  &a_iffcode,
                                    const std::string  &b_clusterCodes,
                                    const std::string  &a_clusterCodes,
                                    const double  &bandwidth,
                                    const double     &transfreqHzBtmp,
                                    const std::string  &vardefs,
                                    const std::string &varpools,
                                    bool bValid,bool bInArraySend = true);

    void publish_updateTargetHandingFollowAgentList(const quint64 &target_index,
                                                    const quint64 &handling_agnt_ids_hash_key,
                                                    const std::vector<quint64>& handling_agent_ids,
                                                    const std::vector<LocationInformationBase> &handling_agent_locations,
                                                    bool bClearOld = true,bool bInArraySend = true);

    void publish_updateTargetHandingThreatStatus(const quint64 &target_index,
                                                 const quint64 &handling_agnt_ids_hash_key,
                                                 E_THREAT_STATUS bThreat, bool bInArraySend = true);

    void publish_updateTargetHandingCognitivepluginStatus(const quint64 &target_index,
                                                          const quint64 &handling_agnt_ids_hash_key,
                                                          const std::string& cognitivepluginname,
                                                          const std::string& cognitivepluginreason,bool bInArraySend = true);

    void publish_updateAgent_content(const quint64 &agentid,
                                     const E_AGENT_CONTENT_TYPE &agentdatatype,
                                     const std::string& datakey,
                                     const std::string& datacontent,bool bInArraySend = true);

    void publish_updateAgent_location(const quint64 &agentid,
                                      const LocationInformationBase &_location,bool bInArraySend = true);


    void publish_update_simparams(const double& step_speed,
                                  const double& step_dt,
                                  const INT32& step_interval,
                                  const double& step_freq,
                                  const INT32& one_second_sim_step_second,
                                  const UINT64& utc_timestamp_begin,
                                  const UINT64& utc_timestamp_cur,
                                  const double& physics_timestamp,
                                  const double& sim_timestamp);


    void publish_update_iffcode(const std::string &iffcode,
                                const E_IFFCODE_CONTENT_TYPE &iffcodedatatype,
                                const UINT64 &ID);


    //////////////////////////////////////////////////////////////////////////////
    //subscribe

    void subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData);
    void subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData);
    void subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData);
    void subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData);
    void subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData);
    void subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData);
    void subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData);
    void subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData);

    void subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData);
    void subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData);

    //////////////////////////////////////////////////////////////////////////////
    void subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData);
    void subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData);
    void subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData);


    void subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData);
    void subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData);
    void subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData);
    void subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData);
    void subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData);
    void subscribe_Agent_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo *pData);
    void subscribe_Agent_location_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation *pData);

    void subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData);
    void subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData);

    //////////////////////////////////////////////////////////////////////////////
    void subscribe_updateSensingGraph(const gaeacomm::SensingConnection *pData);
    void subscribe_updateTargetInfoList(const gaeacomm::TargetInformationBase_ex *pData);
    void subscribe_TargetHandingInformation_content(const gaeacomm::TargetHandingInformationBase_content *pData);
    void subscribe_TargetHandingInformation_threatstatus(const gaeacomm::TargetHandingInformationBase_threatstatus *pData);
    void subscribe_TargetHandingInformation_agentdetect(const gaeacomm::TargetHandingInformationBase_agentdetect *pData);
    void subscribe_TargetHandingInformation_followagent(const gaeacomm::TargetHandingInformationBase_followagent *pData,const LocationInformationBase &agentlocation);
    void subscribe_TargetHandingInformation_cognitiveplugin(const gaeacomm::TargetHandingInformationBase_cognitiveplugin *pData);
    void subscribe_updateEdgeInfoList(const gaeacomm::EdgeInformation *pData);


    //////////////////////////////////////////////////////////////////////////////
    //deal
    bool getSensingConnectionHash(const quint64 &agntbid,
                                  const quint64 &modsig,
                                  const std::list<quint8> &usages,
                                  SensingConnectionHash &scs,
                                  SensingConnectionHash &scs_invalid);

    AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS getSensingConnectiones(const std::vector<UINT64> &queryagentids = std::vector<UINT64>());


    TARGETHANDING_INFOOMATION getTargetInformations(bool bSortByTagetIndex,
                                                    const std::vector<UINT64> &querytargetindx = std::vector<UINT64>(),
                                                    const std::vector<UINT64> &querymodsig = std::vector<UINT64>());


    std::vector<gaeacomm::EdgeInformation> getEdgeInfoList();

    void getEdgeInfoList_move(EDGE_INFOS& _edges);

    std::vector<double> target_mean_location(const UINT64 & agentbid, const std::string& agent_iffcode, const UINT64 &targetindex);

    std::unordered_map<TARGETHANDING_KEY, std::tuple<LocationInformationBase,std::unordered_set<UINT64>> > get_all_target_handling_id_location(const UINT64 &agentid, const std::string &agent_iffcode);
    std::unordered_map<TARGETHANDING_KEY, bool> get_all_target_handling_ids(const UINT64 &agentid, const std::string &agent_iffcode);

    std::optional<LocationInformationBase>  get_target_handling_id_location(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key);

    std::unordered_map<TARGETHANDING_KEY, std::list<std::tuple<std::string, std::string>> > get_all_target_handling_cognitiveplugin_by_agentdetect(const UINT64 &agentid, const std::string &agent_iffcode);

    std::unordered_map<TARGETHANDING_KEY, LocationInformationBase> get_target_handling_id_location(const UINT64 & agentbid, const std::string& agent_iffcode, const UINT64 &targetindex);

    std::unordered_map<UINT64, bool> get_target_handling_followagent(const UINT64 & agentbid, const std::string& agent_iffcode, const UINT64 &targetindex);
    std::optional<std::unordered_map<UINT64, bool>> get_target_handling_followagent(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key);


    TARGETHANDING_INFOS get_all_target_handling_handleinfos(const std::vector<TARGETHANDING_KEY> &querytargethandingids = std::vector<TARGETHANDING_KEY>());


    std::optional<gaeacomm::E_THREAT_STATUS>  getTargetHandingThreadStatus(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key);


    std::optional<agentinfo> get_agent_info(const UINT64& _agentid);

    std::optional<LocationInformationBase> get_agent_location(const UINT64& _agentid);

    std::optional<std::string> get_agent_iffcode(const UINT64& _agentid);

    std::optional<std::string> get_agent_commstackconfig(const UINT64& _agentid);

    std::optional<std::string> get_agent_patterndata(const UINT64& _agentid);

    std::optional<std::string> get_agent_agentdata(const UINT64& _agentid);

    std::optional<std::unordered_map<std::string, std::tuple<std::string, bool> > > get_agent_mosigs(const UINT64& _agentid);

    std::optional<std::unordered_map<std::string,std::string>> get_agent_modsig_fields(const UINT64& _agentid);

    std::optional<std::unordered_map<UINT64,std::string>> get_agent_childs(const UINT64& _agentid);

    std::optional<std::unordered_map<UINT64,std::string>> get_agent_parents(const UINT64& _agentid);

    bool is_agent_attached(const UINT64& _agentid);

    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> getAttachChildAgentids(const UINT64 & agentid, bool isAttached = false, bool bContainsParent = true);
    std::list<std::tuple<UINT64,E_AGENT_RELATIONSHIP>> getCollaborateAgentids(const UINT64 & agentid);

    std::optional<std::pair<UINT64, UINT64>> get_attach_relationship(const UINT64 & agentaid, const UINT64 & agentbid);
    bool is_attach_relationship(const UINT64 & parentid, const UINT64 & childid);

    simparam get_simparams();

    std::optional<UINT64> get_iffcode_fusion_id(const std::string& iffcode);

    std::optional<std::string> get_fusion_id_iffcode(const UINT64& fusiong_id);

    std::optional<iffcodeinfo> get_iffcodeinfo(const std::string& iffcode);




public:
    void clearTargetHandingInformationBase_followagents(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key);

    LocationInformationBase get_locationinfo(const quint64 &agent_bid,
                                             const std::string &agent_iffcode,
                                             const quint64 &target_index_,
                                             const quint64 &handling_agnt_ids_hash_key,
                                             const double &rt_sense_lon,
                                             const double &rt_sense_lat,
                                             const double &rt_sense_hgt,
                                             const int &rt_sense_ref,
                                             const double &rt_sense_sim_timestamp);

    void SensingConnectionSerializeProto(::msg::ProcessTransInfo::msg_SensingConnection *dst, const gaeacomm::SensingConnection& src);
    void SensingConnectionDeSerializeProto(gaeacomm::SensingConnection &dst, const ::msg::ProcessTransInfo::msg_SensingConnection* src);


    void TargetInformationBase_exSerializeProto(::msg::ProcessTransInfo::msg_TargetInformationBase *dst, const gaeacomm::TargetInformationBase_ex& src);
    void TargetInformationBase_exDeSerializeProto(gaeacomm::TargetInformationBase_ex &dst, const ::msg::ProcessTransInfo::msg_TargetInformationBase* src);


    void EdgeInformationSerializeProto(::msg::ProcessTransInfo::msg_EdgeInformation *dst, const EdgeInformation& src);
    void EdgeInformationDeSerializeProto(gaeacomm::EdgeInformation &dst, const ::msg::ProcessTransInfo::msg_EdgeInformation* src);


    std::vector<gaeacomm::TargetHandingInformationBase_followagent> getTargetHandingInformationBase_followagents(const quint64 &target_index, const quint64 &handling_agnt_ids_hash_key);
    bool getTargetHandingAgentDetectStatus(const TARGETHANDING_KEY& _TARGETHANDING_KEY);

    //////////////////////////////////////////////////////////////////////////////
    //Serialize / DeSerialize

    void TargetHandingInformationBase_content_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_content *dst, const TargetHandingInformationBase_content& src);
    void TargetHandingInformationBase_content_DeSerializeProto(TargetHandingInformationBase_content& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *src);


    void TargetHandingInformationBase_threatstatus_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *dst, const TargetHandingInformationBase_threatstatus& src);
    void TargetHandingInformationBase_threatstatus_DeSerializeProto(TargetHandingInformationBase_threatstatus& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *src);

    void TargetHandingInformationBase_agentdetect_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *dst, const TargetHandingInformationBase_agentdetect& src);
    void TargetHandingInformationBase_agentdetect_DeSerializeProto(TargetHandingInformationBase_agentdetect& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *src);

    void TargetHandingInformationBase_followagent_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *dst, const TargetHandingInformationBase_followagent& src);
    void TargetHandingInformationBase_followagent_DeSerializeProto(TargetHandingInformationBase_followagent& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *src);

    void TargetHandingInformationBase_cognitiveplugin_SerializeProto(::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *dst, const TargetHandingInformationBase_cognitiveplugin& src);
    void TargetHandingInformationBase_cognitiveplugin_DeSerializeProto(TargetHandingInformationBase_cognitiveplugin& dst, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *src);

    void AgentInfo_SerializeProto(::msg::ProcessTransInfo::msg_AgentInfo *dst, const AgentInfo_item& src);
    void AgentLocation_SerializeProto(::msg::ProcessTransInfo::msg_AgentLocation *dst, const AgentLocation_item& src);

private:

    template<typename T,typename U, typename M, typename O>
    void publish_proto_data(const E_TRANS_MSG_TYPE& _channelmask, T& msg, const U& orimsg, M serialzefunc, O subscribefunc)
    {
        if(m_channelmask & _channelmask)
        {
            if(m_publishes.find(_channelmask) != m_publishes.end())
            {
                CommChannelProtoPublish<T> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<T> *>(m_publishes.at(_channelmask));
                if(pPublishChannel)
                {
                    serialzefunc(&msg, orimsg);
                    pPublishChannel->sendProtoData(msg);
                }
            }
        }
        subscribefunc(&orimsg);
    };

    void deal_sync_data_return_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
public:
    template<typename T>
    void publish_proto_data_array(const E_TRANS_MSG_TYPE& _channelmask, T& msg)
    {
        if(m_channelmask & _channelmask)
        {
            if(m_publishes.find(_channelmask) != m_publishes.end())
            {
                CommChannelProtoPublish<T> *pPublishChannel = dynamic_cast<CommChannelProtoPublish<T> *>(m_publishes.at(_channelmask));
                if(pPublishChannel)
                {
                    pPublishChannel->sendProtoData(msg);
                }
            }
        }
    };
    template<typename T>
    void update_publish_sync_pack_index_to_redis(const std::string& topic, const T& array_pack)
    {
        RedisManager::getInstance().set_hash(SettingsConfig::getInstance().getTopicChannelFormat(topic).c_str(),
                                             QCoreApplication::applicationName().toStdString()+"_publish",
                                             QString::number(array_pack.publish_info().sync_pack_index()).toStdString());
    }
private:

    template<typename T>
    void init_publish_sync_pack_index_to_return(const std::string& topic, T& array_pack)
    {
        array_pack.mutable_publish_info()->set_publish_from_id(0);
        array_pack.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        array_pack.mutable_publish_info()->set_sync_pack_index(0);

        if(m_info_sync_return_channels.find(topic) == m_info_sync_return_channels.end())
        {
            COMM_CHANNEL_INFO _sync_channel_return = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(topic+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
            gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(_sync_channel_return,std::bind(&ConnectionChannels::deal_sync_data_return_callback,this,std::placeholders::_1,std::placeholders::_2));
            m_info_sync_return_channels.insert(std::make_pair(topic, std::move(_sync_channel_return)));
        }

        //        RedisManager::getInstance().set_hash(SettingsConfig::getInstance().getTopicChannelFormat(topic).c_str(),
        //                                        QCoreApplication::applicationName().toStdString()+"_publish",
        //                                        QString::number(array_pack.publish_info().sync_pack_index()).toStdString());
    }

    void update_subscribe_sync_pack_index_to_src(const std::string& topic, UINT64& sync_pack_index, const UINT64& val)
    {
        sync_pack_index = val;
        if(m_info_sync_channels.find(topic) == m_info_sync_channels.end())
        {
            COMM_CHANNEL_INFO _sync_channel = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(topic+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
            m_info_sync_channels.insert(std::make_pair(topic, std::move(_sync_channel)));
        }
        const COMM_CHANNEL_INFO& _sync_channel = m_info_sync_channels.at(topic);

        QJsonObject jsonobj;
        jsonobj.insert("src",QCoreApplication::applicationName()+"_subscribe");
        jsonobj.insert("index",(INT32)sync_pack_index);
        QString content_sync = aos::AosKernelCommon::json_object_to_string(jsonobj);

        gaeactorcomm::GaeactorComm::getInstance().sendData(_sync_channel, content_sync.toStdString());

        //        RedisManager::getInstance().set_hash(SettingsConfig::getInstance().getTopicChannelFormat(topic).c_str(),
        //                                        QCoreApplication::applicationName().toStdString()+"_subscribe",
        //                                        QString::number(sync_pack_index).toStdString());
    }



    template<typename T>
    void deal_sync_array_pack_publish(const std::string& topic, const T& array_pack, QReadWriteLock& _mutex, const E_TRANS_MSG_TYPE& _E_TRANS_MSG_TYPE)
    {
        if(is_sync_array_pack_empty(array_pack, _mutex))
        {
            return;
        }

        bool bNeedSync = false;

        UINT64 cur_index = cur_index = get_sync_array_pack_index(array_pack, _mutex);


        QReadWriteLock *pmutex = nullptr;
        std::unordered_map<QString,UINT32> * psync_status = nullptr;;

        if(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR == topic)
        {
            pmutex = &m_updatetargethanding_followagent_sync_status_mutex;
            psync_status = &m_updatetargethanding_followagent_sync_status;
        }
        else if(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR == topic)
        {
            pmutex = &m_updatetargethanding_cognitiveplugin_sync_mutex;
            psync_status = &m_updatetargethanding_cognitiveplugin_sync_status;
        }
        else if(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR == topic)
        {
            pmutex = &m_agent_content_status_mutex;
            psync_status = &m_agent_content_sync_status;
        }

        if(pmutex && psync_status)
        {
            QReadLocker locker(pmutex);
            for(auto modsigitor = psync_status->begin(); modsigitor != psync_status->end(); modsigitor++)
            {
                if(modsigitor->first.startsWith(QCoreApplication::applicationName()))
                {
                    continue;
                }
                auto other_sync_index = modsigitor->second;
                if(cur_index != other_sync_index)
                {
                    bNeedSync = true;
                    break;
                }
            }
        }

        bool bClear = bNeedSync ? false : true;
        publish_proto_array_channel(_E_TRANS_MSG_TYPE, bClear);
    }

    template<typename T>
    UINT64 get_sync_array_pack_index(const T& array_pack, QReadWriteLock& _mutex)
    {
        QReadLocker locker(&_mutex);
        return array_pack.publish_info().sync_pack_index();
    }

    template<typename T>
    bool is_sync_array_pack_empty(const T& array_pack, QReadWriteLock& _mutex)
    {
        QReadLocker locker(&_mutex);
        return (array_pack.array_elements_size() == 0)? true : false;
    }

    template<typename T>
    void clear_array_elements(T& array_pack, QReadWriteLock& _mutex)
    {
        QReadLocker locker(&_mutex);
        array_pack.clear_array_elements();
    }


    template<typename T,typename U>
    void append_array_elements_items(T& array_pack, U && item, QReadWriteLock& _mutex)
    {
        QWriteLocker locker(&_mutex);
        auto old_index = array_pack.publish_info().sync_pack_index();
        *array_pack.add_array_elements() = std::move(item);
        array_pack.mutable_publish_info()->set_publish_from_id(0);
        array_pack.mutable_publish_info()->set_time_stamp(stdutils::OriDateTime::getCurrentUTCTimeStampMSecs());
        array_pack.mutable_publish_info()->set_sync_pack_index(old_index+1);
    }



    void reset_agent_infos();

private:
    std::unordered_map<E_TRANS_MSG_TYPE, CommChannelBase*> m_publishes;
    std::unordered_map<E_TRANS_MSG_TYPE, CommChannelBase*> m_subscribes;
private:
    QReadWriteLock m_targetinfo_remove_callback_mutex;
    targetinfo_remove_callback m_targetinfo_remove_callback;

#ifdef USING_CONCURRENT_HASH_MAP_EX
    void *m_target_infos_ptr;

    void * m_target_infos_targetindex_bid_iffcode_ptr;

    void * m_target_infos_bid_iffcode_ptr;

    void * m_target_infos_targetindex_modsig_ptr;

    void * m_target_infos_targetindex_ptr;

    void * m_target_infos_modsig_ptr;

    void * m_edge_infos_ptr;
    void * m_sensingconnections_ptr;
    void * m_targethanding_infos_ptr;
    void * m_agent_instance_infos_ptr;
    void * m_agent_instance_locationinfos_ptr;
    void * m_iffcode_fusion_id_ptr;
    void * m_fusion_id_iffcode_ptr;
    void * m_agentdetect_targethandings_ptr;

    QReadWriteLock m_simparams_mutex;
    simparam m_simparams;

#else
    QReadWriteLock m_sensingconnections_mutex;
    AGENTB_MODSIG_AGENTA_SENSINGCONNCTIONS m_sensingconnections;

    QReadWriteLock m_edge_infos_mutex;
    EDGE_INFOS m_edge_infos;


    QReadWriteLock m_target_infos_mutex;
    TARGET_INFOS m_target_infos;

    QReadWriteLock m_target_infos_targetindex_bid_iffcode_mutex;
    TARGET_INFOS_SEARCH_TARGETINDEX_BID_IFFCODE m_target_infos_targetindex_bid_iffcode;

    QReadWriteLock m_target_infos_bid_iffcode_mutex;
    TARGET_INFOS_KEY_SEARCH_BID_IFFCODE m_target_infos_bid_iffcode;

    QReadWriteLock m_target_infos_targetindex_modsig_mutex;
    TARGET_INFOS_KEY_SEARCH_TARGETINDEX_MODSIG m_target_infos_targetindex_modsig;

    QReadWriteLock m_target_infos_targetindex_mutex;
    TARGET_INFOS_KEY_SEARCH_TARGETINDEX m_target_infos_targetindex;

    QReadWriteLock m_target_infos_modsig_mutex;
    TARGET_INFOS_KEY_SEARCH_MODSIG m_target_infos_modsig;


    QReadWriteLock m_targethanding_infos_mutex;
    TARGETHANDING_INFOS m_targethanding_infos;


    QReadWriteLock m_agent_instance_infos_mutex;
    std::unordered_map<UINT64, agentinfo> m_agent_instance_infos;

    QReadWriteLock m_agent_instance_locationinfos_mutex;
    std::unordered_map<UINT64, LocationInformationBase> m_agent_instance_locationinfos;

    QReadWriteLock m_simparams_mutex;
    simparam m_simparams;


    QReadWriteLock m_iffcodes_mutex;
    std::unordered_map<std::string, iffcodeinfo> m_iffcode_fusion_id;
    std::unordered_map<UINT64, std::string> m_fusion_id_iffcode;

    QReadWriteLock m_agentdetect_targethandings_mutex;
    std::unordered_map<TARGET_KEY, std::unordered_map<TARGETHANDING_KEY, bool>> m_agentdetect_targethandings;
#endif


    UINT64 m_channelmask;
private:

    QReadWriteLock m_sensingconnection_versions_mutex;
    std::unordered_map<gaeacomm::SensingConnectionKey,
                       gaeacomm::SensingConnection,
                       gaeacomm::SensingConnectionKeyHash> m_sensingconnection_versions;

    QReadWriteLock m_sensingConnections_array_mutex;
    std::unordered_map<gaeacomm::SensingConnectionKey,
                       gaeacomm::SensingConnection,
                       gaeacomm::SensingConnectionKeyHash> m_sensingConnections_array;

    QReadWriteLock m_targetInformationBases_array_mutex;
    std::unordered_map<TARGET_KEY, gaeacomm::TargetInformationBase_ex> m_targetInformationBases_array;

    QReadWriteLock m_edgeInformations_array_mutex;
    std::unordered_map<EDGE_KEY, gaeacomm::EdgeInformation> m_edgeInformations_array;

    QReadWriteLock m_targetHandingInformation_contents_array_mutex;
    std::unordered_map<TARGETHANDING_KEY, gaeacomm::TargetHandingInformationBase_content> m_targetHandingInformation_contents_array;

    QReadWriteLock m_targetHandingInformation_threatstatuss_array_mutex;
    std::unordered_map<TARGETHANDING_KEY, gaeacomm::TargetHandingInformationBase_threatstatus> m_targetHandingInformation_threatstatuss_array;

    QReadWriteLock m_targetHandingInformation_agentdetcts_array_mutex;
    std::unordered_map<TARGET_KEY, gaeacomm::TargetHandingInformationBase_agentdetect> m_targetHandingInformation_agentdetcts_array;

    QReadWriteLock m_targetHandingInformation_followagents_array_mutex;
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array* m_targetHandingInformation_followagents_array;
    UINT64 m_targetHandingInformation_followagents_array_sync_pack_index;


    QReadWriteLock m_targetHandingInformation_cognitiveplugins_array_mutex;
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array* m_targetHandingInformation_cognitiveplugins_array;
    UINT64 m_targetHandingInformation_cognitiveplugins_array_sync_pack_index;

    QReadWriteLock m_agentInfo_array_mutex;
    ::msg::ProcessTransInfo::msg_AgentInfo_array* m_agentInfo_array;
    UINT64 m_agentInfo_array_sync_pack_index;


    //DECLARE_SYNC_VARIABLE(::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array, targetHandingInformation_followagents_array);

    //    DECLARE_SYNC_VARIABLE(::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array, targetHandingInformation_cognitiveplugins_array);

    //DECLARE_SYNC_VARIABLE(::msg::ProcessTransInfo::msg_AgentInfo_array, agentInfo_array);

    QReadWriteLock m_agentLocations_array_mutex;
    std::unordered_map<UINT64, gaeacomm::AgentLocation_item> m_agentLocations_array;

    std::unordered_map<std::string, COMM_CHANNEL_INFO> m_info_sync_channels;
    std::unordered_map<std::string, COMM_CHANNEL_INFO> m_info_sync_return_channels;

    QReadWriteLock m_updatetargethanding_cognitiveplugin_sync_mutex;
    std::unordered_map<QString,UINT32> m_updatetargethanding_cognitiveplugin_sync_status;
    QReadWriteLock m_agent_content_status_mutex;
    std::unordered_map<QString,UINT32> m_agent_content_sync_status;
    QReadWriteLock m_updatetargethanding_followagent_sync_status_mutex;
    std::unordered_map<QString,UINT32> m_updatetargethanding_followagent_sync_status;

};
}

#endif // CONNECTIONCHANNELS_H
