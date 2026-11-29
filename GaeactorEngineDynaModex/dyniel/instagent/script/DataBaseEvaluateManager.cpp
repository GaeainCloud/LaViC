#include "DataBaseEvaluateManager.h"
#include <sqlite_orm/sqlite_orm.h>
#include "settingsconfig.h"

#include "ScriptHelper.h"
#include <sqlite3.h>

#include "GaeaComm.h"


#include "head_define.h"
#include "AgentHandle.h"

using namespace sqlite_orm;
namespace VariablesSpace {

#pragma pack(1)

    struct tagAgentPos
    {
        UINT64 infoindex;
        INT32 messagecode;
        UINT64 agentid;
        UINT64 timestamp;
        char doeconfigsig[32];
        char doeinstsignature[32];
        char agentkeyword[64];
        double sim_time;
        double  time_step;
        double  path_length;
        double  longitude;
        double  latitude;
        double  amsl;
        INT32   ref;
        double  roll;
        double  pitch;
        double  yaw;
        double  speed;

        INT32   missionable;
        INT32   isnavigating;
        INT32   working_AgentLifeSpanstatus;
        INT32   clear_AgentLifeSpanstatus;

        UINT64 parentagentid;
    };

    struct tagAgentPos_ex
    {
        INT32 id;
        UINT64 infoindex;
        UINT64 agentid;
        UINT64 timestamp;
        std::string agentkeyword;
        double sim_time;
        double  time_step;
        double  path_length;
        double  longitude;
        double  latitude;
        double  amsl;
        INT32   ref;
        double  roll;
        double  pitch;
        double  yaw;
        double  speed;

        INT32   missionable;
        INT32   isnavigating;
        INT32   working_AgentLifeSpanstatus;
        INT32   clear_AgentLifeSpanstatus;

        UINT64 parentagentid;
    };


    struct tagUserDefs
    {
        UINT64 infoindex;
        INT32 messagecode;
        UINT64 agentid;
        UINT64 timestamp;
        char doeconfigsig[32];
        char doeinstsignature[32];
        double sim_time;
        std::string  userdefs_content;
    };

    struct tagUserdefItem
    {
        INT32 id;
        UINT64 infoindex;
        UINT64 agentid;
        UINT64 timestamp;
        double sim_time;
        std::string varname;
        INT32 content_integer;
        double content_number;
        std::string content_string;
        double content_position_x;
        double content_position_y;
        double content_position_z;
        double content_location_lon;
        double content_location_lat;
        double content_location_hgt;
        INT32 content_location_ref;
        double content_sim_timestamp;
        std::string data_type;

        tagUserdefItem()
        {
            id = 0;
            infoindex = 0;
            agentid = 0;
            timestamp = 0;
            sim_time = 0.0;
            content_integer = 0.0;
            content_number = 0.0;
            content_position_x = 0.0;
            content_position_y = 0.0;
            content_position_z = 0.0;
            content_location_lon = 0.0;
            content_location_lat = 0.0;
            content_location_hgt = 0.0;
            content_location_ref = 0.0;
            content_sim_timestamp = 0.0;
        }
    };



    struct tagIntervalVar
    {
        UINT64 infoindex;
        INT32 messagecode;
        UINT64 agentid;
        UINT64 timestamp;
        char doeconfigsig[32];
        char doeinstsignature[32];
        double sim_time;

        double fbb_alon;
        double fbb_alat;
        double fbb_ahgt;
        double fbb_abdist;
        INT32  fbb_aref;
        double fbb_asimtime;
        UINT64  fbb_aid;
        UINT8  fbb_usage;
        UINT64  fbb_modsig;
        INT32  fbb_field;

        UINT64  fbb_poi_key;
        UINT64  fbb_bid;

        double fbb_blon;
        double fbb_blat;
        double fbb_bhgt;
        INT32  fbb_bref;
        double fbb_bsimtime;

        double fbb_event_type;
        double fbb_event_timestamp;

        UINT64  fbb_a_sensingid;

        UINT64  fbb_self_id;
        char  fbb_self_iffcode[32];
        char  fbb_a_iffcode[32];
        char  fbb_b_iffcode[32];

        double fbb_sensorulidType;
        double fbb_entityulidType;
    };


    struct tagIntervalVar_ex
    {
        INT32 id;
        UINT64 infoindex;
        UINT64 agentid;
        UINT64 timestamp;
        double sim_time;

        double fbb_alon;
        double fbb_alat;
        double fbb_ahgt;
        double fbb_abdist;
        INT32  fbb_aref;
        double fbb_asimtime;
        UINT64  fbb_aid;
        UINT8  fbb_usage;
        UINT64  fbb_modsig;
        INT32  fbb_field;

        UINT64  fbb_poi_key;
        UINT64  fbb_bid;

        double fbb_blon;
        double fbb_blat;
        double fbb_bhgt;
        INT32  fbb_bref;
        double fbb_bsimtime;

        double fbb_event_type;
        double fbb_event_timestamp;

        UINT64  fbb_a_sensingid;

        UINT64  fbb_self_id;
        std::string  fbb_self_iffcode;
        std::string  fbb_a_iffcode;
        std::string  fbb_b_iffcode;

        double fbb_sensorulidType;
        double fbb_entityulidType;
    };


    struct tagOODAItem
    {
        INT32 id;
        UINT64 infoindex;
        std::string src;
        std::string dst;
        UINT64 src_agentid;
        UINT64 dst_agentid;
        std::string ooda_type;
        double ooda_sim_timestamp;
        double src_lon;
        double src_lat;
        double src_hgt;
        int src_ref;
        double src_sim_timestamp;
        double dst_lon;
        double dst_lat;
        double dst_hgt;
        int dst_ref;
        double dst_sim_timestamp;
    };



    struct tagActionItem
    {
        INT32 id;
        UINT64 infoindex;
        UINT64 agentid;
        UINT64 timestamp;
        double sim_time;
        std::string actionkeyword;
        std::string actioncalltype;
        bool actived;
        INT32 axnRunningPlan;

        UINT64 childagentid;
        UINT64 parentagentid;
        bool attachstatus;
        std::string actioncontent;
    };



    struct tagAgentInfoItem
    {
        INT32 id;
        UINT64 infoindex;
        UINT64 agentid;
        UINT64 timestamp;
        double sim_time;

        std::string agentname;
        std::string agentkey;
        std::string agentiffcode;
        std::string agentlabel;
        std::string agentclusterCodes;
        std::string agentasmParentPath;
    };

    struct tagRader_key_ParamsItem
    {
        INT32 id;
        UINT64 packindex;
        UINT64 agentid;
        UINT64 sensingmod_sig;
        INT32 transtargetid;
        UINT64 sigture;
        std::string key_array_json;
    };

    struct tagRader_content_Item
    {
        INT32 id;
        UINT64 sigture;
        std::string contentname;
        std::string contents_array_json;
    };


    struct tagRaderParamsItem
    {
        INT32 id;
        UINT64 packindex;
        UINT64 agentid;
        UINT64 sensingmod_sig;
        INT32 transtargetid;
        UINT64 sigture;
        std::string contentname;
        std::string key_array_json;
        std::string contents_array_json;
    };

    struct tag_db_targethandinghandleinfo
    {
        INT32 id;
        UINT64     target_index;
        UINT64     fusion_id;
        bool bvalid;
        double      rt_target_lon_;
        double      rt_target_lat_;
        double      rt_target_hgt_;
        int         rt_target_ref_;
        double      rt_target_sim_timestamp;
        double      speed;
        double      roll;
        double      pitch;
        double      azimuth;
        bool locationbvalid_;
        bool locationbvalid_ex;
        std::string threatstatus_str;
        UINT64 threatstatus_code;
        bool threatstatus_valid;
        std::string followagentsstr;
        std::string agentdetectstr;
        std::string cognitivepluginsstr;
    };

    struct tag_db_agentinfo
    {
        INT32 id;
        UINT64     agentid;
        std::string iffcode;
        std::string modsig_infos;
        std::string modsig_field_infos;
        std::string patterndata;
        std::string agentdata;
        std::string commstackconfig;
        std::string _childs;
        std::string _parents;

    };

    struct tag_db_simparam {

        INT32 id;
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


    struct tag_db_iffcodeinfo
    {
        INT32 id;
        std::string     iffcode;
        UINT64 fusion_id;
        std::string iff_agentss;
    };

    struct tag_db_frametext
    {
        INT32 id;
        UINT64    agentIdSnd;
        UINT64    agentIdRcv;
        std::string cmmstkUsage;
        std::string engineKeyedName;
        std::string frameHexTxt;
        std::string frameHexTxtori;
    };

#pragma pack()





inline auto init_Storage(const std::string& path) {
    using namespace sqlite_orm;
    auto storage_agentpos_instance = make_storage(
        path,
        make_table("agentpos",
                   make_column("id", &tagAgentPos_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagAgentPos_ex::infoindex),
                   make_column("agentid", &tagAgentPos_ex::agentid),
                   make_column("timestamp", &tagAgentPos_ex::timestamp),
                   make_column("agentkeyword", &tagAgentPos_ex::agentkeyword),
                   make_column("sim_time", &tagAgentPos_ex::sim_time),
                   make_column("time_step", &tagAgentPos_ex::time_step),
                   make_column("path_length", &tagAgentPos_ex::path_length),
                   make_column("longitude", &tagAgentPos_ex::longitude),
                   make_column("latitude", &tagAgentPos_ex::latitude),
                   make_column("amsl", &tagAgentPos_ex::amsl),
                   make_column("ref", &tagAgentPos_ex::ref),
                   make_column("roll", &tagAgentPos_ex::roll),
                   make_column("pitch", &tagAgentPos_ex::pitch),
                   make_column("yaw", &tagAgentPos_ex::yaw),
                   make_column("speed", &tagAgentPos_ex::speed),
                   make_column("missionable", &tagAgentPos_ex::missionable),
                   make_column("isnavigating", &tagAgentPos_ex::isnavigating),
                   make_column("working_AgentLifeSpanstatus", &tagAgentPos_ex::working_AgentLifeSpanstatus),
                   make_column("clear_AgentLifeSpanstatus", &tagAgentPos_ex::clear_AgentLifeSpanstatus),
                   make_column("parentagentid", &tagAgentPos_ex::parentagentid)),
        make_table("intervalvar",
                   make_column("id", &tagIntervalVar_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagIntervalVar_ex::infoindex),
                   make_column("agentid", &tagIntervalVar_ex::agentid),
                   make_column("timestamp", &tagIntervalVar_ex::timestamp),
                   make_column("sim_time", &tagIntervalVar_ex::sim_time),
                   make_column("fbb_alon", &tagIntervalVar_ex::fbb_alon),
                   make_column("fbb_alat", &tagIntervalVar_ex::fbb_alat),
                   make_column("fbb_ahgt", &tagIntervalVar_ex::fbb_ahgt),
                   make_column("fbb_abdist", &tagIntervalVar_ex::fbb_abdist),
                   make_column("fbb_aref", &tagIntervalVar_ex::fbb_aref),
                   make_column("fbb_asimtime", &tagIntervalVar_ex::fbb_asimtime),
                   make_column("fbb_aid", &tagIntervalVar_ex::fbb_aid),
                   make_column("fbb_usage", &tagIntervalVar_ex::fbb_usage),
                   make_column("fbb_modsig", &tagIntervalVar_ex::fbb_modsig),
                   make_column("fbb_field", &tagIntervalVar_ex::fbb_field),
                   make_column("fbb_poi_key", &tagIntervalVar_ex::fbb_poi_key),
                   make_column("fbb_bid", &tagIntervalVar_ex::fbb_bid),
                   make_column("fbb_blon", &tagIntervalVar_ex::fbb_blon),
                   make_column("fbb_blat", &tagIntervalVar_ex::fbb_blat),
                   make_column("fbb_bhgt", &tagIntervalVar_ex::fbb_bhgt),
                   make_column("fbb_bref", &tagIntervalVar_ex::fbb_bref),
                   make_column("fbb_bsimtime", &tagIntervalVar_ex::fbb_bsimtime),
                   make_column("fbb_event_type", &tagIntervalVar_ex::fbb_event_type),
                   make_column("fbb_event_timestamp", &tagIntervalVar_ex::fbb_event_timestamp),
                   make_column("fbb_a_sensingid", &tagIntervalVar_ex::fbb_a_sensingid),
                   make_column("fbb_self_id", &tagIntervalVar_ex::fbb_self_id),
                   make_column("fbb_self_iffcode", &tagIntervalVar_ex::fbb_self_iffcode),
                   make_column("fbb_a_iffcode", &tagIntervalVar_ex::fbb_a_iffcode),
                   make_column("fbb_b_iffcode", &tagIntervalVar_ex::fbb_b_iffcode),
                   make_column("fbb_sensorulidType", &tagIntervalVar_ex::fbb_sensorulidType),
                   make_column("fbb_entityulidType", &tagIntervalVar_ex::fbb_entityulidType)),
        make_table("ooda",
                   make_column("id", &tagOODAItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagOODAItem::infoindex),
                   make_column("src", &tagOODAItem::src),
                   make_column("dst", &tagOODAItem::dst),
                   make_column("src_agentid", &tagOODAItem::src_agentid),
                   make_column("dst_agentid", &tagOODAItem::dst_agentid),
                   make_column("ooda_type", &tagOODAItem::ooda_type),
                   make_column("ooda_sim_timestamp", &tagOODAItem::ooda_sim_timestamp),
                   make_column("src_lon", &tagOODAItem::src_lon),
                   make_column("src_lat", &tagOODAItem::src_lat),
                   make_column("src_hgt", &tagOODAItem::src_hgt),
                   make_column("src_ref", &tagOODAItem::src_ref),
                   make_column("src_sim_timestamp", &tagOODAItem::src_sim_timestamp),
                   make_column("dst_lon", &tagOODAItem::dst_lon),
                   make_column("dst_lat", &tagOODAItem::dst_lat),
                   make_column("dst_hgt", &tagOODAItem::dst_hgt),
                   make_column("dst_ref", &tagOODAItem::dst_ref),
                   make_column("dst_sim_timestamp", &tagOODAItem::dst_sim_timestamp)),
        make_table("userdef",
                   make_column("id", &tagUserdefItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagUserdefItem::infoindex),
                   make_column("agentid", &tagUserdefItem::agentid),
                   make_column("timestamp", &tagUserdefItem::timestamp),
                   make_column("sim_time", &tagUserdefItem::sim_time),
                   make_column("varname", &tagUserdefItem::varname),
                   make_column("content_integer", &tagUserdefItem::content_integer),
                   make_column("content_number", &tagUserdefItem::content_number),
                   make_column("content_string", &tagUserdefItem::content_string),
                   make_column("content_position_x", &tagUserdefItem::content_position_x),
                   make_column("content_position_y", &tagUserdefItem::content_position_y),
                   make_column("content_position_z", &tagUserdefItem::content_position_z),
                   make_column("content_location_lon", &tagUserdefItem::content_location_lon),
                   make_column("content_location_lat", &tagUserdefItem::content_location_lat),
                   make_column("content_location_hgt", &tagUserdefItem::content_location_hgt),
                   make_column("content_location_ref", &tagUserdefItem::content_location_ref),
                   make_column("content_sim_timestamp", &tagUserdefItem::content_sim_timestamp),
                   make_column("data_type", &tagUserdefItem::data_type)),
        make_table("actionexec",
                   make_column("id", &tagActionItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagActionItem::infoindex),
                   make_column("agentid", &tagActionItem::agentid),
                   make_column("timestamp", &tagActionItem::timestamp),
                   make_column("sim_time", &tagActionItem::sim_time),
                   make_column("actionkeyword", &tagActionItem::actionkeyword),
                   make_column("actioncalltype", &tagActionItem::actioncalltype),
                   make_column("actioncontent", &tagActionItem::actioncontent),
                   make_column("actived", &tagActionItem::actived),
                   make_column("axnRunningPlan", &tagActionItem::axnRunningPlan),
                   make_column("childagentid", &tagActionItem::childagentid),
                   make_column("parentagentid", &tagActionItem::parentagentid),
                   make_column("attachstatus", &tagActionItem::attachstatus)),
        make_table("agentinfo",
                   make_column("id", &tagAgentInfoItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("infoindex", &tagAgentInfoItem::infoindex),
                   make_column("agentid", &tagAgentInfoItem::agentid),
                   make_column("timestamp", &tagAgentInfoItem::timestamp),
                   make_column("sim_time", &tagAgentInfoItem::sim_time),
                   make_column("agentkey", &tagAgentInfoItem::agentkey),
                   make_column("agentname", &tagAgentInfoItem::agentname),
                   make_column("agentiffcode", &tagAgentInfoItem::agentiffcode),
                   make_column("agentlabel", &tagAgentInfoItem::agentlabel),
                   make_column("agentclusterCodes", &tagAgentInfoItem::agentclusterCodes),
                   make_column("agentasmParentPath", &tagAgentInfoItem::agentasmParentPath)),
        make_table("keysinfo",
                   make_column("id", &tagRader_key_ParamsItem::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("packindex", &tagRader_key_ParamsItem::packindex),
                   make_column("agentid", &tagRader_key_ParamsItem::agentid),
                   make_column("sensingmod_sig", &tagRader_key_ParamsItem::sensingmod_sig),
                   make_column("transtargetid", &tagRader_key_ParamsItem::transtargetid),
                   make_column("sigture", &tagRader_key_ParamsItem::sigture),
                   make_column("key_array_json", &tagRader_key_ParamsItem::key_array_json)),
        make_table("contentsinfo",
                   make_column("id", &tagRader_content_Item::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("sigture", &tagRader_content_Item::sigture),
                   make_column("contentname_array_json", &tagRader_content_Item::contentname),
                   make_column("contents_array_json", &tagRader_content_Item::contents_array_json)),
        make_table("sensingconnection",
                   make_column("id", &gaeacomm::SensingConnection::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agnt_aid_", &gaeacomm::SensingConnection::agnt_aid_),
                   make_column("agnt_bid_", &gaeacomm::SensingConnection::agnt_bid_),
                   make_column("modsig_", &gaeacomm::SensingConnection::modsig_),
                   make_column("fldmd_id_", &gaeacomm::SensingConnection::fldmd_id_),
                   make_column("frq_mnv_", &gaeacomm::SensingConnection::frq_mnv_),
                   make_column("frq_sdv_", &gaeacomm::SensingConnection::frq_sdv_),
                   make_column("frq_dst_", &gaeacomm::SensingConnection::frq_dst_),
                   make_column("frq_scl_", &gaeacomm::SensingConnection::frq_scl_),
                   make_column("frq_usg_", &gaeacomm::SensingConnection::frq_usg_),
                   make_column("pwr0_watts_", &gaeacomm::SensingConnection::pwr0_watts_),
                   make_column("ppgt_mdl_", &gaeacomm::SensingConnection::ppgt_mdl_),
                   make_column("direction_pitch_", &gaeacomm::SensingConnection::direction_pitch_),
                   make_column("direction_azimuth_", &gaeacomm::SensingConnection::direction_azimuth_),
                   make_column("emgwpty_", &gaeacomm::SensingConnection::emgwpty_),
                   make_column("sndwpty_", &gaeacomm::SensingConnection::sndwpty_),
                   make_column("gaingraph_", &gaeacomm::SensingConnection::gaingraph_),
                   make_column("sndrcv_", &gaeacomm::SensingConnection::sndrcv_),
                   make_column("alon_", &gaeacomm::SensingConnection::alon_),
                   make_column("alat_", &gaeacomm::SensingConnection::alat_),
                   make_column("ahgt_", &gaeacomm::SensingConnection::ahgt_),
                   make_column("aref_", &gaeacomm::SensingConnection::aref_),
                   make_column("aphysical_timestamp", &gaeacomm::SensingConnection::aphysical_timestamp),
                   make_column("a_roll", &gaeacomm::SensingConnection::a_roll),
                   make_column("a_pitch", &gaeacomm::SensingConnection::a_pitch),
                   make_column("a_yaw", &gaeacomm::SensingConnection::a_yaw),
                   make_column("a_speed", &gaeacomm::SensingConnection::a_speed),
                   make_column("asim_timestamp_", &gaeacomm::SensingConnection::asim_timestamp_),
                   make_column("blon_", &gaeacomm::SensingConnection::blon_),
                   make_column("blat_", &gaeacomm::SensingConnection::blat_),
                   make_column("bhgt_", &gaeacomm::SensingConnection::bhgt_),
                   make_column("bref_", &gaeacomm::SensingConnection::bref_),
                   make_column("bphysical_timestamp", &gaeacomm::SensingConnection::bphysical_timestamp),
                   make_column("b_roll", &gaeacomm::SensingConnection::b_roll),
                   make_column("b_pitch", &gaeacomm::SensingConnection::b_pitch),
                   make_column("b_yaw", &gaeacomm::SensingConnection::b_yaw),
                   make_column("b_speed", &gaeacomm::SensingConnection::b_speed),
                   make_column("bsim_timestamp_", &gaeacomm::SensingConnection::bsim_timestamp_),
                   make_column("distab_", &gaeacomm::SensingConnection::distab_),
                   make_column("timestamp_", &gaeacomm::SensingConnection::timestamp_),
                   make_column("bvalid_", &gaeacomm::SensingConnection::bvalid_)),

        make_table("targetinfomation",
                   make_column("id", &gaeacomm::TargetInformationBase_ex::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("target_index_", &gaeacomm::TargetInformationBase_ex::target_index_),
                   make_column("sensor_modsig_id_", &gaeacomm::TargetInformationBase_ex::sensor_modsig_id_),
                   make_column("sensor_route_id_", &gaeacomm::TargetInformationBase_ex::sensor_route_id_),
                   make_column("sensor_core_id_", &gaeacomm::TargetInformationBase_ex::sensor_core_id_),
                   make_column("agent_bid", &gaeacomm::TargetInformationBase_ex::agent_bid),
                   make_column("rt_target_lon_", &gaeacomm::TargetInformationBase_ex::rt_target_lon_),
                   make_column("rt_target_lat_", &gaeacomm::TargetInformationBase_ex::rt_target_lat_),
                   make_column("rt_target_hgt_", &gaeacomm::TargetInformationBase_ex::rt_target_hgt_),
                   make_column("rt_target_ref_", &gaeacomm::TargetInformationBase_ex::rt_target_ref_),
                   make_column("rt_target_sim_timestamp", &gaeacomm::TargetInformationBase_ex::rt_target_sim_timestamp),
                   make_column("handling_agnt_ids_hash_key", &gaeacomm::TargetInformationBase_ex::handling_agnt_ids_hash_key),
                   make_column("lifespan_ms_", &gaeacomm::TargetInformationBase_ex::lifespan_ms_),
                   make_column("update_timestamp_", &gaeacomm::TargetInformationBase_ex::update_timestamp_),
                   make_column("bvalid_", &gaeacomm::TargetInformationBase_ex::bvalid_),
                   make_column("iffcode", &gaeacomm::TargetInformationBase_ex::iffcode)),
        make_table("edgeinfomation",
                   make_column("id", &gaeacomm::EdgeInformation::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("n1",&gaeacomm::EdgeInformation::n1),
                   make_column("n2",&gaeacomm::EdgeInformation::n2),
                   make_column("bpositive",&gaeacomm::EdgeInformation::bpositive),
                   make_column("n1status",&gaeacomm::EdgeInformation::n1status),
                   make_column("n2status",&gaeacomm::EdgeInformation::n2status),
                   make_column("tmplmodsig",&gaeacomm::EdgeInformation::tmplmodsig),
                   make_column("modsig_id",&gaeacomm::EdgeInformation::modsig_id),
                   make_column("snr",&gaeacomm::EdgeInformation::snr),
                   make_column("sinr",&gaeacomm::EdgeInformation::sinr),
                   make_column("frqusage",&gaeacomm::EdgeInformation::frqusage),
                   make_column("b_iffcode",&gaeacomm::EdgeInformation::b_iffcode),
                   make_column("a_iffcode",&gaeacomm::EdgeInformation::a_iffcode),
                   make_column("b_clustercodes",&gaeacomm::EdgeInformation::b_clustercodes),
                   make_column("a_clustercodes",&gaeacomm::EdgeInformation::a_clustercodes),
                   make_column("bandwidth",&gaeacomm::EdgeInformation::bandwidth),
                   make_column("transfreqhzbtmp",&gaeacomm::EdgeInformation::transfreqhzbtmp),
                   make_column("vardefs",&gaeacomm::EdgeInformation::vardefs),
                   make_column("varpools",&gaeacomm::EdgeInformation::varpools),
                   make_column("bvalid",&gaeacomm::EdgeInformation::bvalid)),

        make_table("targethanding",
                   make_column("id", &tag_db_targethandinghandleinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("target_index", &tag_db_targethandinghandleinfo::target_index),
                   make_column("fusion_id", &tag_db_targethandinghandleinfo::fusion_id),
                   make_column("bvalid", &tag_db_targethandinghandleinfo::bvalid),
                   make_column("rt_target_lon_", &tag_db_targethandinghandleinfo::rt_target_lon_),
                   make_column("rt_target_lat_", &tag_db_targethandinghandleinfo::rt_target_lat_),
                   make_column("rt_target_hgt_", &tag_db_targethandinghandleinfo::rt_target_hgt_),
                   make_column("rt_target_ref_", &tag_db_targethandinghandleinfo::rt_target_ref_),
                   make_column("rt_target_sim_timestamp", &tag_db_targethandinghandleinfo::rt_target_sim_timestamp),
                   make_column("speed", &tag_db_targethandinghandleinfo::speed),
                   make_column("roll", &tag_db_targethandinghandleinfo::roll),
                   make_column("pitch", &tag_db_targethandinghandleinfo::pitch),
                   make_column("azimuth", &tag_db_targethandinghandleinfo::azimuth),
                   make_column("locationbvalid_", &tag_db_targethandinghandleinfo::locationbvalid_),
                   make_column("locationbvalid_ex", &tag_db_targethandinghandleinfo::locationbvalid_ex),
                   make_column("threatstatus_str", &tag_db_targethandinghandleinfo::threatstatus_str),
                   make_column("threatstatus_code", &tag_db_targethandinghandleinfo::threatstatus_code),
                   make_column("threatstatus_valid", &tag_db_targethandinghandleinfo::threatstatus_valid),
                   make_column("followagentsstr", &tag_db_targethandinghandleinfo::followagentsstr),
                   make_column("agentdetectstr", &tag_db_targethandinghandleinfo::agentdetectstr),
                   make_column("cognitivepluginsstr", &tag_db_targethandinghandleinfo::cognitivepluginsstr)),
        make_table("agentrunningdata",
                   make_column("id", &tag_db_agentinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agentid", &tag_db_agentinfo::agentid),
                   make_column("iffcode", &tag_db_agentinfo::iffcode),
                   make_column("modsig_infos", &tag_db_agentinfo::modsig_infos),
                   make_column("modsig_field_infos", &tag_db_agentinfo::modsig_field_infos),
                   make_column("patterndata", &tag_db_agentinfo::patterndata),
                   make_column("agentdata", &tag_db_agentinfo::agentdata),
                   make_column("commstackconfig", &tag_db_agentinfo::commstackconfig),
                   make_column("_childs", &tag_db_agentinfo::_childs),
                   make_column("_parents", &tag_db_agentinfo::_parents)),
        make_table("simparam",
                   make_column("id", &tag_db_simparam::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("step_speed", &tag_db_simparam::step_speed),
                   make_column("step_dt", &tag_db_simparam::step_dt),
                   make_column("step_interval", &tag_db_simparam::step_interval),
                   make_column("step_freq", &tag_db_simparam::step_freq),
                   make_column("one_second_sim_step_second", &tag_db_simparam::one_second_sim_step_second),
                   make_column("utc_timestamp_begin", &tag_db_simparam::utc_timestamp_begin),
                   make_column("utc_timestamp_cur", &tag_db_simparam::utc_timestamp_cur),
                   make_column("physics_timestamp", &tag_db_simparam::physics_timestamp),
                   make_column("sim_timestamp", &tag_db_simparam::sim_timestamp)),
        make_table("iffcodeinfo",
                   make_column("id", &tag_db_iffcodeinfo::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("iffcode", &tag_db_iffcodeinfo::iffcode),
                   make_column("fusion_id", &tag_db_iffcodeinfo::fusion_id),
                   make_column("iff_agentss", &tag_db_iffcodeinfo::iff_agentss)),
        make_table("frametext",
                   make_column("id", &tag_db_frametext::id,sqlite_orm::primary_key().autoincrement()),
                   make_column("agentIdSnd", &tag_db_frametext::agentIdSnd),
                   make_column("agentIdRcv", &tag_db_frametext::agentIdRcv),
                   make_column("cmmstkUsage", &tag_db_frametext::cmmstkUsage),
                   make_column("engineKeyedName", &tag_db_frametext::engineKeyedName),
                   make_column("frameHexTxt", &tag_db_frametext::frameHexTxt),
                   make_column("frameHexTxtori", &tag_db_frametext::frameHexTxtori))
        );

    storage_agentpos_instance.sync_schema();
    return storage_agentpos_instance;
}

tagSqlResultItem::tagSqlResultItem()
{
    result.clear();
}
tagSqlResultItem::tagSqlResultItem(const tagSqlResultItem& other)
{
    if (this != &other) // 自赋值检查
    {
        result = other.result;
    }
}
tagSqlResultItem::tagSqlResultItem(tagSqlResultItem&& other)
{
    if (this != &other) // 自赋值检查
    {
        result = std::move(other.result);
    }
}
tagSqlResultItem& tagSqlResultItem::operator=(const tagSqlResultItem& other)
{
    if (this != &other) // 自赋值检查
    {
        result = other.result;
    }
    return *this;
}
bool tagSqlResultItem::operator==(const tagSqlResultItem& other) const
{
    return result == other.result;
}
bool tagSqlResultItem::operator!=(const tagSqlResultItem& other) const
{
    return !(*this == other);
}
bool tagSqlResultItem::operator<(const tagSqlResultItem& other) const
{
    return result.size() < other.result.size();
}

std::string tagSqlResultItem::operator[](const std::string& key) {
    return result[key];
}

std::string tagSqlResultItem::to_string() const
{
    std::stringstream ss;
    ss << " result:" << map_to_string(result) << "\n";
    return ss.str();
}
void tagSqlResultItem::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
{
    AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
}

tagSqlExecItem::tagSqlExecItem()
    :sql(""),
    m_pDataBaseSaveManager(nullptr)
{
    ret_val.clear();
}
tagSqlExecItem::tagSqlExecItem(const tagSqlExecItem& other)
{
    if (this != &other) // 自赋值检查
    {
        sql = other.sql;
        m_pDataBaseSaveManager = other.m_pDataBaseSaveManager;
        ret_val = other.ret_val;
    }
}
tagSqlExecItem::tagSqlExecItem(tagSqlExecItem&& other)
{
    if (this != &other) // 自赋值检查
    {
        sql = std::move(other.sql);
        m_pDataBaseSaveManager = other.m_pDataBaseSaveManager;
        ret_val = std::move(other.ret_val);
    }
}

tagSqlExecItem& tagSqlExecItem::operator=(const tagSqlExecItem& other)
{
    if (this != &other) // 自赋值检查
    {
        sql = other.sql;
        m_pDataBaseSaveManager = other.m_pDataBaseSaveManager;
        ret_val = other.ret_val;
    }
    return *this;
}

bool tagSqlExecItem::operator==(const tagSqlExecItem& other) const
{
    return sql == other.sql &&
        m_pDataBaseSaveManager == other.m_pDataBaseSaveManager &&
        ret_val == other.ret_val;
}

bool tagSqlExecItem::operator != (const tagSqlExecItem& other) const
{
    return !(*this == other);
}

bool tagSqlExecItem::operator<(const tagSqlExecItem& other) const
{
    if (sql != other.sql)
        return sql < other.sql;
    return ret_val.size() < other.ret_val.size();
}

tagSqlResultItem& tagSqlExecItem::operator[](size_t i) {
    if (i >= ret_val.size()) throw std::out_of_range("List index out of range");
    auto it = ret_val.begin();
    std::advance(it, i);
    return *it;
}
int tagSqlExecItem::size() const
{
    return ret_val.size();
}
std::string tagSqlExecItem::to_string() const
{
    std::stringstream ss;
    ss << "sql:[" << sql << " ]\n result:" << container_to_string(ret_val) << "\n";
    return ss.str();
}
void tagSqlExecItem::printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const
{
    AgentHandleProcessorPool::instance().script_trace_print(to_string(), pChaiScriptInstance.get());
}

DataBaseEvaluateManager &DataBaseEvaluateManager::getInstance()
{
    static DataBaseEvaluateManager configmanager;
    return configmanager;
}

DataBaseEvaluateManager::DataBaseEvaluateManager()
    :m_sqlite_mutex(nullptr)
//    :m_sqlite_mutex(new QMutex(QMutex::Recursive))
{

}


DataBaseEvaluateManager::~DataBaseEvaluateManager()
{
    //if(m_sqlite_mutex)
    //{
    //    delete m_sqlite_mutex;
    //}
}

int DataBaseEvaluateManager::callback(void *paramobj, int argc, char **argv, char **azColName)
{
    tagSqlExecItem *psqlitem = reinterpret_cast<tagSqlExecItem *>(paramobj);
    if(psqlitem)
    {
        tagSqlResultItem sqlitem;
        std::ostringstream ss;
        for (int i = 0; i < argc; i++)
        {
            if(argv[i] != nullptr)
            {
                sqlitem.result.insert(std::make_pair(azColName[i], argv[i]));
            }
            else
            {
                ss <<azColName[i]<<" "<<"empty \n";
                sqlitem.result.insert(std::make_pair(azColName[i], ""));
            }
        }
        const std::string& str = ss.str();
        if (!str.empty())
        {
            AgentHandleProcessorPool::instance().script_trace_print(ss.str(),nullptr);
        }

//        psqlitem->m_pDataBaseSaveManager->deal_sql_result(psqlitem, val);
        if(!sqlitem.result.empty())
        {
            psqlitem->ret_val.push_back(std::move(sqlitem));
        }
    }
    return 0;
}

void DataBaseEvaluateManager::exec_item(tagSqlExecItem &sqlitem)
{
    using namespace sqlite_orm;
#if 0
    std::string path = "D:/project/WorkProject_20240402001152/bin/win64/202412070657-00000/default/debugdata/gaeactor_data.db";
#else
    std::string path = SettingsConfig::getInstance().get_log_dir(SettingsConfig::E_LOG_DIR_TYPE_DEBUGINFO_CFG).toStdString()+"/gaeactor_data.db";
#endif
    if(m_sqlite_mutex)
    {
        QMutexLocker locker(m_sqlite_mutex);

        auto storage_instance = init_Storage(path);
        auto selectStatement = storage_instance.prepare(select(count<tagAgentInfoItem>()));

        sqlite3 *db = selectStatement.con.get();
        char *zErrMsg = nullptr;

        //    // 打开数据库
        //    int rc = sqlite3_open(path.c_str(), &db);
        //    if (rc) {
        //        fprintf(stderr, "can not open db: %s\n", sqlite3_errmsg(db));
        //    } else {
        //        fprintf(stdout, "db open succeed\n");
        //    }

        //    std::cout<<" --------------------------------------------------------------------------- \n";
        // 执行SQL语句
        if(db)
        {
            int rc = sqlite3_exec(db, sqlitem.sql.c_str(), &DataBaseEvaluateManager::callback, (void*)&sqlitem, &zErrMsg);
            if (rc != SQLITE_OK)
            {
                fprintf(stderr, "SQL error: %s\n", zErrMsg);
                sqlite3_free(zErrMsg);
            }
        }
    }
}

void DataBaseEvaluateManager::sql_exec(tagSqlExecItem &sqlitem)
{
    sqlitem.m_pDataBaseSaveManager = this;
    exec_item(sqlitem);
}

void DataBaseEvaluateManager::deal_sql_result(const tagSqlExecItem *psqlitem, const std::unordered_map<std::string,std::string>& val)
{
    if(psqlitem == nullptr)
    {
        return;
    }

    std::ostringstream ss;
    ss <<" exec sql "<<psqlitem->sql<<"\n";
    auto itor = val.begin();
    while(itor != val.end())
    {
        ss <<itor->first<<" "<<itor->second<<"\n";
        itor++;
    }
    AgentHandleProcessorPool::instance().script_trace_print(ss.str(),nullptr);
}

tagSqlExecItem DataBaseEvaluateManager::exec_sql(const std::string& sqlstr)
{
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlstr;
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_target_agent_action_count(const QString &iffcode, const QString &actionkeyword)
{

    QString sqlorigin = QString("SELECT COUNT(*) "
                                "FROM actionexec ae "
                                "JOIN agentinfo ai ON ai.agentid = ae.agentid "
                                "WHERE ai.agentlabel = '%1' AND ae.actionkeyword = '%2'").arg(iffcode).arg(actionkeyword);

    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}


tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_target_agent_action_timestamp(const QString &iffcode, const QString &actionkeyword)
{
    QString sqlorigin = QString("SELECT ae.agentid,ae.sim_time,ae.actionkeyword,ae.actioncalltype "
                                "FROM actionexec ae "
                                "JOIN agentinfo ai ON ai.agentid = ae.agentid "
                                "WHERE ai.agentlabel = '%1' AND ae.actionkeyword = '%2'").arg(iffcode).arg(actionkeyword);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_ooda_count(const QString &iffcode, const QStringList &oodatypes)
{
    QString typeors;
    for(int i = 0; i < oodatypes.size(); i++)
    {
        if(i!=0)
        {
            typeors += QString(" or o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
        else
        {
            typeors += QString("o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
    }
    QString sqlorigin = QString("SELECT COUNT(DISTINCT o.dst) AS ooda_dst_count "
                                "FROM ooda o "
                                "JOIN agentinfo a ON o.src_agentid= a.agentid "
                                "WHERE (%1) "
                                "AND a.agentlabel = '%2'").arg(typeors).arg(iffcode);

    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_ooda_index(const QString &iffcode, const QStringList &oodatypes,int index)
{
    QString typeors;
    for(int i = 0; i < oodatypes.size(); i++)
    {
        if(i!=0)
        {
            typeors += QString(" or o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
        else
        {
            typeors += QString("o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
    }

    QString sqlorigin = QString("WITH RankedAddEvents AS ( "
                                 "  SELECT "
                                 "    o.src_agentid, "
                                 "    o.ooda_type, "
                                 "    o.ooda_sim_timestamp, "
                                 "    o.dst, "
                                 "    ROW_NUMBER() OVER (PARTITION BY o.dst ) AS rn "
                                 "  FROM ooda o "
                                 "  JOIN agentinfo a ON o.src_agentid = a.agentid "
                                 "  WHERE (%1) "
                                 "  AND a.agentlabel = '%2' "
                                 ") "
                                 "SELECT "
                                 "  src_agentid, "
                                 "  ooda_type, "
                                 "  dst, "
                                 "  ooda_sim_timestamp "
                                 "FROM "
                                 "  RankedAddEvents "
                                 "WHERE "
                                 "  rn = %3").arg(typeors).arg(iffcode).arg(index);

    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detect_times(const QString &iffcode_a, const QString &iffcode_b, const UINT8 &usage, int fbb_event_type_a, int fbb_event_type_b)
{
    QString sqlorigin = QString("SELECT "
                                "   id, "
                                "   fbb_aid, "
                                "   fbb_bid, "
                                "   fbb_usage, "
                                "   fbb_event_type, "
                                "   fbb_event_timestamp, "
                                "   CASE "
                                "       WHEN fbb_event_type = %4 AND LAG(fbb_event_type) OVER (ORDER BY id) = %5 THEN fbb_event_timestamp - LAG(fbb_event_timestamp) OVER (ORDER BY id) "
                                "       ELSE 0 "
                                "   END AS detected_timestamp_interval "
                                "FROM  "
                                "   intervalvar "
                                "WHERE fbb_aid IN ( "
                                "    SELECT agentid "
                                "    FROM agentinfo "
                                "    WHERE agentlabel = '%1') AND fbb_bid IN ( "
                                "    SELECT agentid "
                                "    FROM agentinfo "
                                "    WHERE agentlabel = '%2') and fbb_event_type in(%5,%4)   and fbb_usage = %3").arg(iffcode_a).arg(iffcode_b).arg(usage).arg(fbb_event_type_a).arg(fbb_event_type_b);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detect_totaltime(const QString &iffcode_a, const QString &iffcode_b, const UINT8 &usage, int fbb_event_type_a, int fbb_event_type_b)
{
    QString sqlorigin = QString("WITH DetectedEventIntervals AS ( "
                                "   SELECT "
                                "      id, "
                                "      fbb_aid, "
                                "      fbb_bid, "
                                "      fbb_usage, "
                                "      fbb_event_type, "
                                "      fbb_event_timestamp, "
                                "      CASE "
                                "          WHEN fbb_event_type = %4 AND LAG(fbb_event_type) OVER (ORDER BY id) = %5 THEN fbb_event_timestamp - LAG(fbb_event_timestamp) OVER (ORDER BY id) "
                                "          ELSE 0 "
                                "      END AS detected_timestamp_interval "
                                "   FROM  "
                                "      intervalvar "
                                "   WHERE fbb_aid IN ( "
                                "       SELECT agentid "
                                "       FROM agentinfo "
                                "       WHERE agentlabel = '%1') AND fbb_bid IN ( "
                                "       SELECT agentid "
                                "       FROM agentinfo "
                                "       WHERE agentlabel = '%2') and fbb_event_type in(%5,%4)  and fbb_usage = %3 "
                                ") "
                                "SELECT "
                                "   fbb_aid, "
                                "   fbb_bid, "
                                "   fbb_usage, "
                                "   sum(detected_timestamp_interval) as total_time "
                                "FROM "
                                "   DetectedEventIntervals").arg(iffcode_a).arg(iffcode_b).arg(usage).arg(fbb_event_type_a).arg(fbb_event_type_b);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detect_time_index(const QString &iffcode_a, const QString &iffcode_b, const UINT8 &usage, int fbb_event_type, int index)
{
    QString sqlorigin = QString("WITH RankedAddEvents AS ( "
                                "   SELECT "
                                "      id, "
                                "      fbb_aid, "
                                "      fbb_bid, "
                                "      fbb_usage, "
                                "      fbb_event_type, "
                                "      fbb_event_timestamp, "
                                "      fbb_abdist, "
                                "      ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "   FROM "
                                "      intervalvar "
                                "   WHERE "
                                "      fbb_aid IN ( "
                                "          SELECT agentid "
                                "          FROM agentinfo "
                                "          WHERE agentlabel = '%1') "
                                "   AND fbb_bid IN ( "
                                "          SELECT agentid "
                                "          FROM agentinfo "
                                "          WHERE agentlabel = '%2') "
                                "   AND fbb_event_type = %3 and fbb_usage = %4 "
                                ") "
                                "SELECT "
                                "   fbb_aid, "
                                "   fbb_bid, "
                                "   fbb_usage, "
                                "   fbb_event_type, "
                                "   fbb_abdist, "
                                "   fbb_event_timestamp "
                                "FROM "
                                "   RankedAddEvents "
                                "WHERE "
                                "   rn = %5").arg(iffcode_a).arg(iffcode_b).arg(fbb_event_type).arg(usage).arg(index);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detect_index_time_with_action(const QString &iffcode_a, const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &actionkeyword, int fbb_event_type, int index )
{
    QString sqlorigin = QString("WITH AEGISDETECTEDDF AS ( "
                                "   WITH RankedAddEvents AS ( "
                                "      SELECT "
                                "         id, "
                                "         fbb_aid, "
                                "         fbb_bid, "
                                "         fbb_usage, "
                                "         fbb_event_type, "
                                "         fbb_event_timestamp, "
                                "         ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "      FROM "
                                "         intervalvar "
                                "      WHERE "
                                "         fbb_aid IN ( "
                                "             SELECT agentid "
                                "             FROM agentinfo "
                                "             WHERE agentlabel = '%1') "
                                "      AND fbb_bid IN ( "
                                "             SELECT agentid "
                                "             FROM agentinfo "
                                "             WHERE agentlabel = '%2') "
                                "      AND fbb_event_type = %3 and fbb_usage = %4 "
                                "   ) "
                                "   SELECT "
                                "      fbb_aid, "
                                "      fbb_bid, "
                                "      fbb_usage, "
                                "      fbb_event_type, "
                                "      fbb_event_timestamp "
                                "   FROM "
                                "      RankedAddEvents "
                                "   WHERE "
                                "      rn = %5 "
                                ") "
                                "SELECT "
                                "   AEDD.*, "
                                "   DFLAUNCH.* , "
                                "   AEDD.fbb_event_timestamp - DFLAUNCH.sim_time  AS timestamp_interval "
                                "FROM "
                                "   ( "
                                "   SELECT ai.agentid, ae.sim_time, ae.actionkeyword, ae.actioncalltype "
                                "   FROM agentinfo ai "
                                "   JOIN actionexec ae ON ai.agentid = ae.agentid "
                                "   WHERE ai.agentlabel = '%6' AND ae.actionkeyword = '%7' "
                                "   )AS DFLAUNCH "
                                "JOIN AEGISDETECTEDDF AEDD").arg(iffcode_a).arg(iffcode_b).arg(fbb_event_type).arg(usage).arg(index).arg(iffcode).arg(actionkeyword);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detect_index_time_with_ooda(const QString &iffcode_a, const QString &iffcode_b, const UINT8 &usage, const QString &iffcode, const QString &ooda_type,int fbb_event_type,int index )
{

    QString sqlorigin = QString("WITH AEGISDETECTEDDF AS ( "
                                "   WITH RankedAddEvents AS ( "
                                "      SELECT "
                                "         id, "
                                "         fbb_aid, "
                                "         fbb_bid, "
                                "         fbb_usage, "
                                "         fbb_event_type, "
                                "         fbb_event_timestamp, "
                                "         ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "      FROM "
                                "         intervalvar "
                                "      WHERE "
                                "         fbb_aid IN ( "
                                "             SELECT agentid "
                                "             FROM agentinfo "
                                "             WHERE agentlabel = '%1') "
                                "      AND fbb_bid IN ( "
                                "             SELECT agentid "
                                "             FROM agentinfo "
                                "             WHERE agentlabel = '%2') "
                                "      AND fbb_event_type = %3 and fbb_usage = %4 "
                                "   ) "
                                "   SELECT "
                                "      fbb_aid, "
                                "      fbb_bid, "
                                "      fbb_usage, "
                                "      fbb_event_type, "
                                "      fbb_event_timestamp "
                                "   FROM "
                                "      RankedAddEvents "
                                "   WHERE "
                                "      rn = %5 "
                                ") "
                                "SELECT "
                                "   AEDD.*, "
                                "   DFLAUNCH.ooda_sim_timestamp - AEDD.fbb_event_timestamp AS timestamp_interval "
                                "FROM "
                                "   ( "
                                "   SELECT o.* "
                                "   FROM ooda o "
                                "   JOIN agentinfo a ON o.src_agentid = a.agentid "
                                "   WHERE a.agentlabel = '%6' AND o.ooda_type = '%7' "
                                "   )AS DFLAUNCH "
                                "JOIN AEGISDETECTEDDF AEDD").arg(iffcode_a).arg(iffcode_b).arg(fbb_event_type).arg(usage).arg(index).arg(iffcode).arg(ooda_type);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_action_action_intervaltime(const QString &iffcode_a, const QString &actionkeyword_a, const QString &iffcode_b, const QString &actionkeyword_b)
{
    QString sqlorigin = QString("WITH ExplodeWorking AS ( "
                                "   SELECT ai.agentid, ae.sim_time, ae.actionkeyword, ae.actioncalltype "
                                "   FROM agentinfo ai "
                                "   JOIN actionexec ae ON ai.agentid = ae.agentid "
                                "   WHERE ai.agentlabel = '%1' AND ae.actionkeyword = '%2' "
                                ") "
                                "SELECT "
                                "   Explode.*, "
                                "   Launch.* , "
                                "   Explode.sim_time - Launch.sim_time AS timestamp_interval FROM "
                                "( "
                                "   SELECT ai.agentid, ae.sim_time, ae.actionkeyword, ae.actioncalltype "
                                "   FROM agentinfo ai "
                                "   JOIN actionexec ae ON ai.agentid = ae.agentid "
                                "   WHERE ai.agentlabel = '%3' AND ae.actionkeyword = '%4' "
                                ")AS Launch "
                                "JOIN ExplodeWorking Explode").arg(iffcode_a).arg(actionkeyword_a).arg(iffcode_b).arg(actionkeyword_b);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_ooda_detectevent_intervaltime(const QString &iffcode_a, const QStringList &oodatypes, const QString &iffcode_m, const QString &iffcode_b, const UINT8 &usage, int fbb_event_type, int oodaindex, int detectindex)
{
    QString typeors;
    for(int i = 0; i < oodatypes.size(); i++)
    {
        if(i!=0)
        {
            typeors += QString(" or o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
        else
        {
            typeors += QString("o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
    }

    QString sqlorigin = QString("WITH OODAEvents AS ( "
                                "   WITH RankedAddEvents AS ( "
                                "      SELECT "
                                "          o.src_agentid, "
                                "          o.ooda_type, "
                                "          o.ooda_sim_timestamp, "
                                "          o.dst, "
                                "          ROW_NUMBER() OVER (PARTITION BY o.dst ) AS rn "
                                "      FROM ooda o "
                                "      JOIN agentinfo a ON o.src_agentid = a.agentid "
                                "      WHERE (%1) "
                                "      AND a.agentlabel = '%2' "
                                "   ) "
                                "   SELECT "
                                "       src_agentid, "
                                "       ooda_type, "
                                "       dst, "
                                "       ooda_sim_timestamp "
                                "   FROM "
                                "       RankedAddEvents "
                                "   WHERE "
                                "       rn = %3 "
                                ") "
                                "SELECT detectevent.*, "
                                "    oodaevents.* , "
                                "    oodaevents.ooda_sim_timestamp -detectevent.fbb_event_timestamp AS timestamp_interval FROM "
                                "( "
                                "WITH RankedAddEvents2 AS ( "
                                "    SELECT "
                                "        id, "
                                "        fbb_aid, "
                                "        fbb_bid, "
                                "        fbb_usage, "
                                "        fbb_event_type, "
                                "        fbb_event_timestamp, "
                                "        ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "    FROM "
                                "        intervalvar "
                                "    WHERE "
                                "        fbb_aid IN ( "
                                "            SELECT agentid "
                                "            FROM agentinfo "
                                "            WHERE agentlabel = '%4') "
                                "    AND fbb_bid IN ( "
                                "            SELECT agentid "
                                "            FROM agentinfo "
                                "            WHERE agentlabel = '%5') "
                                "    AND fbb_event_type = %6 and fbb_usage = %7 "
                                ") "
                                "SELECT "
                                "    fbb_aid, "
                                "    fbb_bid, "
                                "    fbb_usage, "
                                "    fbb_event_type, "
                                "    fbb_event_timestamp "
                                "FROM "
                                "    RankedAddEvents2 "
                                "WHERE "
                                "    rn = %8 "
                                ")AS detectevent "
                                "JOIN OODAEvents oodaevents").arg(typeors).arg(iffcode_a).arg(oodaindex).arg(iffcode_m).arg(iffcode_b).arg(fbb_event_type).arg(usage).arg(detectindex);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_ooda_action_intervaltime(const QString &iffcode_a, const QStringList &oodatypes, const QString &iffcode_b, const QString &actionkeyword, int oodaindex)
{
    QString typeors;
    for(int i = 0; i < oodatypes.size(); i++)
    {
        if(i!=0)
        {
            typeors += QString(" or o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
        else
        {
            typeors += QString("o.ooda_type = '%1'").arg(oodatypes.at(i));
        }
    }

    QString sqlorigin = QString("WITH OODAEvents AS ( "
                                "   WITH RankedAddEvents AS ( "
                                "       SELECT "
                                "           o.src_agentid, "
                                "           o.ooda_type, "
                                "           o.ooda_sim_timestamp, "
                                "           o.dst, "
                                "           ROW_NUMBER() OVER (PARTITION BY o.dst ) AS rn "
                                "       FROM ooda o "
                                "       JOIN agentinfo a ON o.src_agentid = a.agentid "
                                "       WHERE (%1) "
                                "       AND a.agentlabel = '%2' "
                                "   ) "
                                "   SELECT "
                                "       src_agentid, "
                                "       ooda_type, "
                                "       dst, "
                                "       ooda_sim_timestamp "
                                "   FROM "
                                "       RankedAddEvents "
                                "   WHERE "
                                "       rn = %3 "
                                ") "
                                "SELECT "
                                "   actionevent.*, "
                                "   oodaevents.* , "
                                "   actionevent.sim_time - oodaevents.ooda_sim_timestamp AS timestamp_interval FROM "
                                "( "
                                "   SELECT ae.* "
                                "   FROM agentinfo ai "
                                "   JOIN actionexec ae ON ai.agentid = ae.agentid "
                                "   WHERE ai.agentlabel = '%4' AND ae.actionkeyword = '%5' "
                                ")AS actionevent "
                                "JOIN OODAEvents oodaevents").arg(typeors).arg(iffcode_a).arg(oodaindex).arg(iffcode_b).arg(actionkeyword);

    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detectevent_action_intervaltime(const QString &iffcode_m, const QString &iffcode_n, const UINT8 &usage, const QString &iffcode_b, const QString &actionkeyword, int fbb_event_type, int detectindex)
{
    QString sqlorigin = QString("WITH DetectedEvents AS ( "
                                "   WITH RankedAddEvents AS ( "
                                "       SELECT "
                                "          id, "
                                "          fbb_aid, "
                                "          fbb_bid, "
                                "          fbb_usage, "
                                "          fbb_event_type, "
                                "          fbb_event_timestamp, "
                                "          ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "       FROM "
                                "          intervalvar "
                                "       WHERE "
                                "          fbb_aid IN ( "
                                "              SELECT agentid "
                                "              FROM agentinfo "
                                "              WHERE agentlabel = '%1') "
                                "              AND fbb_bid IN ( "
                                "                  SELECT agentid "
                                "                  FROM agentinfo "
                                "                  WHERE agentlabel = '%2') "
                                "       AND fbb_event_type = %3 and fbb_usage = %4 "
                                "   ) "
                                "   SELECT "
                                "      fbb_aid, "
                                "      fbb_bid, "
                                "      fbb_usage, "
                                "      fbb_event_type, "
                                "      fbb_event_timestamp "
                                "   FROM "
                                "      RankedAddEvents "
                                "   WHERE "
                                "      rn = %5 "
                                ") "
                                "SELECT "
                                "   actionevent.*, "
                                "   Detected.* , "
                                "   actionevent.sim_time - Detected.fbb_event_timestamp AS timestamp_interval FROM "
                                "( "
                                "   SELECT ae.* "
                                "   FROM agentinfo ai "
                                "   JOIN actionexec ae ON ai.agentid = ae.agentid "
                                "   WHERE ai.agentlabel = '%6' AND ae.actionkeyword = '%7' "
                                ")AS actionevent "
                                "JOIN DetectedEvents Detected").arg(iffcode_m).arg(iffcode_n).arg(fbb_event_type).arg(usage).arg(detectindex).arg(iffcode_b).arg(actionkeyword);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_detectevent_detectevent_intervaltime(const QString &iffcode_m_a, const QString &iffcode_n_a, const UINT8 &usage_a, const QString &iffcode_m_b, const QString &iffcode_n_b, const UINT8 &usage_b, int fbb_event_type_a, int fbb_event_type_b, int detectindex_a, int detectindex_b)
{
    QString sqlorigin = QString("WITH DETECTEventsa AS ( "
                                "   WITH RankedAddEventsa AS ( "
                                "       SELECT "
                                "           id, "
                                "           fbb_aid, "
                                "           fbb_bid, "
                                "           fbb_usage, "
                                "           fbb_event_type, "
                                "           fbb_event_timestamp, "
                                "           ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "        FROM "
                                "           intervalvar "
                                "        WHERE "
                                "           fbb_aid IN ( "
                                "               SELECT agentid "
                                "               FROM agentinfo "
                                "               WHERE agentlabel = '%1') "
                                "        AND fbb_bid IN ( "
                                "           SELECT agentid "
                                "           FROM agentinfo "
                                "           WHERE agentlabel = '%2') "
                                "        AND fbb_event_type = %3 and fbb_usage = %4 "
                                "    ) "
                                "   SELECT "
                                "       fbb_aid, "
                                "       fbb_bid, "
                                "       fbb_usage, "
                                "       fbb_event_type, "
                                "       fbb_event_timestamp "
                                "   FROM "
                                "       RankedAddEventsa "
                                "   WHERE "
                                "       rn = %5 "
                                ") "
                                "SELECT "
                                "   detecteventb.*, "
                                "   detecteventa.* , "
                                "   detecteventa.fbb_event_timestamp -detecteventb.fbb_event_timestamp AS timestamp_interval FROM "
                                "( "
                                "   WITH RankedAddEventsb AS ( "
                                "       SELECT "
                                "           id, "
                                "           fbb_aid, "
                                "           fbb_bid, "
                                "           fbb_usage, "
                                "           fbb_event_type, "
                                "           fbb_event_timestamp, "
                                "           ROW_NUMBER() OVER (PARTITION BY fbb_event_type ORDER BY id) AS rn "
                                "       FROM "
                                "           intervalvar "
                                "       WHERE "
                                "           fbb_aid IN ( "
                                "               SELECT agentid "
                                "               FROM agentinfo "
                                "               WHERE agentlabel = '%6') "
                                "       AND fbb_bid IN ( "
                                "            SELECT agentid "
                                "            FROM agentinfo "
                                "            WHERE agentlabel = '%7') "
                                "       AND fbb_event_type = %8 and fbb_usage = %9 "
                                "    ) "
                                "    SELECT "
                                "       fbb_aid, "
                                "       fbb_bid, "
                                "       fbb_usage, "
                                "       fbb_event_type, "
                                "       fbb_event_timestamp "
                                "    FROM "
                                "       RankedAddEventsb "
                                "    WHERE "
                                "       rn = %10 "
                                ")AS detecteventb "
                                "JOIN DETECTEventsa detecteventa").arg(iffcode_m_a).arg(iffcode_n_a).arg(fbb_event_type_a).arg(usage_a).arg(detectindex_a).arg(iffcode_m_b).arg(iffcode_n_b).arg(fbb_event_type_b).arg(usage_b).arg(detectindex_b);
    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}

tagSqlExecItem DataBaseEvaluateManager::sql_exec_get_ooda_ooda_intervaltime(const QString &iffcode_a, const QStringList &oodatypes_a, const QString &iffcode_b, const QStringList &oodatypes_b, int oodaindex_a, int oodaindex_b)
{

    QString typeors_a;
    for(int i = 0; i < oodatypes_a.size(); i++)
    {
        if(i!=0)
        {
            typeors_a += QString(" or o.ooda_type = '%1'").arg(oodatypes_a.at(i));
        }
        else
        {
            typeors_a += QString("o.ooda_type = '%1'").arg(oodatypes_a.at(i));
        }
    }


    QString typeors_b;
    for(int i = 0; i < oodatypes_a.size(); i++)
    {
        if(i!=0)
        {
            typeors_b += QString(" or o.ooda_type = '%1'").arg(oodatypes_b.at(i));
        }
        else
        {
            typeors_b += QString("o.ooda_type = '%1'").arg(oodatypes_b.at(i));
        }
    }

    QString sqlorigin = QString("WITH oodaEventsa AS ( "
                                "   WITH RankedAddEventsa AS ( "
                                "      SELECT "
                                "         o.src_agentid, "
                                "         o.ooda_type, "
                                "         o.ooda_sim_timestamp, "
                                "         o.dst, "
                                "         ROW_NUMBER() OVER (PARTITION BY o.dst ) AS rn "
                                "      FROM ooda o "
                                "      JOIN agentinfo a ON o.src_agentid = a.agentid "
                                "      WHERE (%1) "
                                "      AND a.agentlabel = '%2' "
                                "   ) "
                                "   SELECT "
                                "       src_agentid, "
                                "       ooda_type, "
                                "       dst, "
                                "       ooda_sim_timestamp "
                                "   FROM "
                                "       RankedAddEventsa "
                                "   WHERE "
                                "   rn = %3 "
                                ") "
                                "SELECT "
                                "   oodaeventb.*, "
                                "   oodaeventa.* , "
                                "   oodaeventa.ooda_sim_timestamp -oodaeventb.ooda_sim_timestamp AS timestamp_interval FROM "
                                "( "
                                "    WITH RankedAddEventsb AS ( "
                                "        SELECT "
                                "           o.src_agentid, "
                                "           o.ooda_type, "
                                "           o.ooda_sim_timestamp, "
                                "           o.dst, "
                                "           ROW_NUMBER() OVER (PARTITION BY o.dst ) AS rn "
                                "        FROM ooda o "
                                "        JOIN agentinfo a ON o.src_agentid = a.agentid "
                                "        WHERE (%4) "
                                "        AND a.agentlabel = '%5' "
                                "        ) "
                                "    SELECT "
                                "       src_agentid, "
                                "       ooda_type, "
                                "       dst, "
                                "       ooda_sim_timestamp "
                                "    FROM "
                                "       RankedAddEventsb "
                                "    WHERE "
                                "       rn = %6 "
                                ")AS oodaeventb "
                                "JOIN oodaEventsa oodaeventa").arg(typeors_a).arg(iffcode_a).arg(oodaindex_a).arg(typeors_b).arg(iffcode_b).arg(oodaindex_b);

    tagSqlExecItem sqlitem;
    sqlitem.sql = sqlorigin.toStdString();
    sql_exec(sqlitem);
    return sqlitem;
}


}
