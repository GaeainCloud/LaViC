#ifndef DATADEFINE_H
#define DATADEFINE_H


#include "head_define.h"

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

struct tag_db_simparam{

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


#endif // DATADEFINE_H
