#ifndef AOS_KERNEL_NPC_GLOBAL_H
#define AOS_KERNEL_NPC_GLOBAL_H

#include <QMap>
#include <QString>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>
#include <QObject>

namespace aos {

DECLARE_CONSTANT_QSTRING(NPCS_MGMT_SERVICE_PORT , "mgmtServicePort")
DECLARE_CONSTANT_QSTRING(NPCS_NPCSRV_SERVICE_PORT , "npcsrvServicePort")
DECLARE_CONSTANT_QSTRING(NPCS_PRESERVED_PORTS , "preservedPorts")
DECLARE_CONSTANT_QSTRING(NPCS_CLIENT_HEARTBEAT_PERIOD , "npcsClientHeartbeatPeriod")
DECLARE_CONSTANT_QSTRING(NPCS_CLIENT_RECONNECT_PERIOD , "npcsClientReconnectPeriod")

// Npc Book acceptable cmds
enum NpcStage2NpcBookCmd // 前端和后端的数据通信关系
{
    NSTG2NB_CMD_INIT_SERVER_CFG_BY_JSON = 0,                  // load server cfg
//    NPCS2NB_CMD_APPEND_1_SERVER_TO_SERVER_CFG = 1,          // append 1 npc server to server cfg
//    NPCS2NB_CMD_REMOVE_1_SERVER_FROM_SERVER_CFG = 2,        // remove 1 npc server from server cfg

    NSTG2NB_CMD_INIT_NNPC_SERVERS = 1,
    NSTG2NB_CMD_REQUEST_NPC_PROFILE = 2,                 // request npc profile

    NSTG2NB_CMD_ENABLE_ALL_SERVER_CFG = 10,           // enable server cfg
    NSTG2NB_CMD_PURGE_ALL_SERVER_CFG = 11,          // disable server cfg

    NSTG2NB_CMD_START_ALL_NPC_SERVERS = 20,           // start all npc servers, start npc play
    NSTG2NB_CMD_STOP__ALL_NPC_SERVERS = 21,           // stop all npc servers, stop npc play
    NSTG2NB_CMD_PURGE_ALL_NPC_SERVERS = 22,          // purge all npc servers

    NSTG2NB_CMD_START_ONE_NPC_SERVER = 23,            // start one npc server with npcsig
    NSTG2NB_CMD_STOP__ONE_NPC_SERVER = 24,            // stop one npc server with npcsig

    NSTG2NB_CMD_LIST__NPC_SERVER_STATUS = 30,         // list npc server status
    NSTG2NB_CMD_LIST__NPC_SERVER_CONTAINERS = 31,     // list npc server containers

    NSTG2NB_CMD_QUIT = 9000,                          // kill NpcBook
    NSTG2NB_CMD_UNDEFINED = 9999
};

// Npc Book to Npc Server cmd
enum NpcBook2NpcServerCmd // 后端1对多的的管理关系
{
    NB2NPCSRV_CMD_ENABLE_NPC_SERVER_CFG = 0,      // enable npc server
    NB2NPCSRV_CMD_START_NPC_SERVER = 1,           // start npc server
    NB2NPCSRV_CMD_STOP_NPC_SERVER = 2,            // stop npc server
    NB2NPCSRV_CMD_PURGE_NPC_SERVER = 3,           // purge npc server
    NB2NPCSRV_CMD_DISABLE_NPC_SERVER_CFG = 4,      // disable npc server

    NB2NPCSRV_CMD_START_1_FILAMENT = 10,           // start one filament in npc server
    NB2NPCSRV_CMD_STOP_1_FILAMENT = 11,            // stop one filament in npc server
    NB2NPCSRV_CMD_UNDEFINED = 9999

};

enum NpcServerRespStatus
{
    // One Kernel Instnace Related Status
    NPCSRV_RESP_OK = 0,
    NPCSRV_RESP_HEARTBEAT = 200, // one instance heartbeat response
    NPCSRV_RESP_STARTED = 201,
    NPCSRV_RESP_STOPPED = 202,
    NPCSRV_RESP_PAUSED = 203,
    NPCSRV_RESP_PROFILE = 300,
    NPCSRV_RESP_AOSK_NPCST_DATA_BODY_DUMPED = 301,

    NPCSRV_RESP_POISONED = 400,
    NPCSRV_RESP_NO_FREE_NPCS = 500,
    NPCSRV_RESP_BAD = 502,

    NPCSRV_RESP_UNDEFINED = 9999

};
enum NpcBookRespStatus {

    NB_RESP_OK = 600,
    NB_RESP_NPCBOOK_DATA_JSON = 601, // 当前NpcBook中的数据全都转储返回
    NB_RESP_NB_HEARTBEAT = 620,      // npc book heartbeat, nth to do with a single instance heartbeat
    NB_RESP_ALL_NPCSERVER_STATUS_LISTED = 622,   // list of npcservers available
    NB_RESP_NB_INITED_BY_JSON = 623, // npc book initialized by json
    NB_RESP_ALL_NPCSERVER_PROFILES_LISTED = 625, // npc book npc server profiles listed
    NB_RESP_NB_INITED_NNPC_SERVERS = 650,  // initialized n npcs servers

    NB_RESP_ALL_NPCSERVER_CONATINERS_LISTED = 651,   // list of npcservers available

    NB_RESP_ALL_SERVER_CFGS_ENABLED = 660,
    NB_RESP_ALL_SERVER_CFGS_PURGED = 661,

    NB_RESP_ONE_NPC_SERVER_STARTED = 662,
    NB_RESP_ONE_NPC_SERVER_STOPPED = 662,

    NB_RESP_NB_NPCSERVERS_ALL_STARTED = 700,
    NB_RESP_NB_NPCSERVERS_ALL_STOPPED = 701,
    NB_RESP_NB_NPCSERVERS_ALL_PURGED = 702,

    NB_RESP_NB_ONE_NPCSERVER_STARTED = 703,
    NB_RESP_NB_ONE_NPCSERVER_STOPPED = 704,

    NB_RESP_NB_NPCSERVER_QTY_REMATCHED_REQUIRED_BY_CONNECTION = 710,
    NB_RESP_NB_NPCSERVER_QTY_REMATCHED_REQUIRED_BY_DISCONNECTION = 711,

    NB_RESP_INITIALIZATION_STARTED = 720,
    NB_RESP_FINALIZATION_STOPPED = 721,
    // resp undefined
    NB_RESP_UNDEFINED = 9999
};

enum NpcServerStatus
{
    NPCSRV_STA_FREE = 0,     // 空闲未注入状态
    NPCSRV_STA_PENDING = 1,  // 悬挂状态，已经发送了实例化的请求，但是尚未实例化状态
    NPCSRV_STA_TAKEN = 2,    // 收到了NpcGroup发送的heartbeat信号，正式设定为占用状态
    NPCSRV_STA_UNDEF = 9999  // 未定义状态
};

struct NpcGroupStatusName : public QMap<NpcServerStatus, QString>
{
    // map command string to command enum option
    NpcGroupStatusName()
    {
        operator[](NPCSRV_STA_FREE) = "Free";
        operator[](NPCSRV_STA_PENDING) = "Pending";
        operator[](NPCSRV_STA_TAKEN) = "Taken";
        operator[](NPCSRV_STA_UNDEF) = "Undef";
    }

    static QList<NpcServerStatus> list()
    {
        QList<NpcServerStatus> l;
        l << NPCSRV_STA_FREE
          << NPCSRV_STA_PENDING
          << NPCSRV_STA_TAKEN
          << NPCSRV_STA_UNDEF
            ;

        return l;
    }
};
DECLARE_CONSTANT_STRUCT_TYPEDEF(NpcGroupStatusName , npc_group_status_to_name)

enum NpcCoreDataSourceType {
    NPC_CORE_DSRC_CSV = 0,
    NPC_CORE_DSRC_INTERPOLATION = 1,
    NPC_CORE_DSRC_STATIC = 2
};

struct NpcCoreDataSourceTypeHelper : public QMap<aos::NpcCoreDataSourceType, QString>
{
    NpcCoreDataSourceTypeHelper()
    {
        operator[](aos::NPC_CORE_DSRC_CSV) = "CSVDumpPlayer";
        operator[](aos::NPC_CORE_DSRC_INTERPOLATION) = "InterpolationPlayer";
        operator[](aos::NPC_CORE_DSRC_STATIC) = "StaticPlayer";
    }

    static QList<aos::NpcCoreDataSourceType> list()
    {
        return QList<aos::NpcCoreDataSourceType>()
               << NPC_CORE_DSRC_CSV
               << NPC_CORE_DSRC_INTERPOLATION
               << NPC_CORE_DSRC_STATIC
            ;
    }
};

struct NpcCoreDataSourceTypeHelper2 : public QMap<QString, aos::NpcCoreDataSourceType>
{
    NpcCoreDataSourceTypeHelper2()
    {
        operator[]("CSVDumpPlayer") = aos::NPC_CORE_DSRC_CSV;
        operator[]("InterpolationPlayer") = aos::NPC_CORE_DSRC_INTERPOLATION;
        operator[]("StaticPlayer") = aos::NPC_CORE_DSRC_STATIC;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(NpcCoreDataSourceTypeHelper , npc_data_src_type_to_name)
DECLARE_CONSTANT_STRUCT_TYPEDEF(NpcCoreDataSourceTypeHelper2 , npc_data_src_name_to_type)


enum InstantiatorClusterSelectorType {
    ICST_ASSIGNED_SELECTION = 1,
    ICST_RANDOMIZED_SELECTION = 2
};

struct InstantiatorClusterSelectorTypeHelper : public QMap<aos::InstantiatorClusterSelectorType, QString>
{
    InstantiatorClusterSelectorTypeHelper()
    {
        operator[](aos::ICST_ASSIGNED_SELECTION) = "assigned";
        operator[](aos::ICST_RANDOMIZED_SELECTION) = "randomize";
    }

    static QList<aos::InstantiatorClusterSelectorType> list()
    {
        return QList<aos::InstantiatorClusterSelectorType>()
               << ICST_ASSIGNED_SELECTION
               << ICST_RANDOMIZED_SELECTION
            ;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(InstantiatorClusterSelectorTypeHelper , inst_clstr_slctr_type_helper)



DECLARE_CONSTANT_QSTRING(npcbook_npcs , "npcs")

// npc config file
DECLARE_CONSTANT_QSTRING(npc_general , "general")
DECLARE_CONSTANT_QSTRING(npc_general_signature , "signature")
DECLARE_CONSTANT_QSTRING(npc_general_engine , "engine")
DECLARE_CONSTANT_QSTRING(npc_general_note , "note")

DECLARE_CONSTANT_QSTRING(npc_playercfg , "playerConfig")
DECLARE_CONSTANT_QSTRING(npc_playercfg_type , "type")
DECLARE_CONSTANT_QSTRING(npc_playercfg_data_source , "dataSource")

DECLARE_CONSTANT_QSTRING(npc_ds_csv_ignore_row_num_ , "ignoreRowNum")
DECLARE_CONSTANT_QSTRING(npc_ds_csv_col_type , "columnType")

DECLARE_CONSTANT_QSTRING(npc_ds_sojson_file_path , "sojsonFilePath")

DECLARE_CONSTANT_QSTRING(npc_ds_config , "config")
DECLARE_CONSTANT_QSTRING(npc_ds_states , "states")
DECLARE_CONSTANT_QSTRING(npc_ds_datasrc , "datasrc")
//DECLARE_CONSTANT_QSTRING(npc_ds_uisrc , "uisrc")

DECLARE_CONSTANT_QSTRING(npc_state_sig , "sig")
DECLARE_CONSTANT_QSTRING(npc_state_display_i18n , "displayi18n")
DECLARE_CONSTANT_QSTRING(npc_state_display_en , "displayen")
DECLARE_CONSTANT_QSTRING(npc_state_uisrc , "uisrc")

DECLARE_CONSTANT_QSTRING(npc_ds_interp_speed , "speed")
DECLARE_CONSTANT_QSTRING(npc_ds_interp_reverse , "reverse")

DECLARE_CONSTANT_QSTRING(npc_data_src_colgrps , "colgrps")
DECLARE_CONSTANT_QSTRING(npc_data_src_msgkey , "msgkey")
DECLARE_CONSTANT_QSTRING(npc_data_src_msgkey_pty , "msgkey")

// npcs config file
DECLARE_CONSTANT_QSTRING(npcs_general , "general")
DECLARE_CONSTANT_QSTRING(npcs_general_group_sig , "groupSig")
DECLARE_CONSTANT_QSTRING(npcs_general_note , "note")
DECLARE_CONSTANT_QSTRING(npcs_general_workingdir , "workingDir")
DECLARE_CONSTANT_QSTRING(npcs_general_engine , "engine")
DECLARE_CONSTANT_QSTRING(npcs_server , "server")
DECLARE_CONSTANT_QSTRING(npcs_server_port , "port")
DECLARE_CONSTANT_QSTRING(npcs_server_protocol , "protocol")
DECLARE_CONSTANT_QSTRING(npcs_general_wall_clock_interv_ms , "wallClockInterv")
DECLARE_CONSTANT_QSTRING(npcs_general_sim_clock_interv_ms , "simClockInterv")

DECLARE_CONSTANT_QSTRING(npcs_transient_status , "status")
DECLARE_CONSTANT_QSTRING(npcs_transient_pclient , "pclient")
DECLARE_CONSTANT_QSTRING(npcs_transient_timeline_fingerprint , "fgrprt")
DECLARE_CONSTANT_QSTRING(npcs_transient_pid , "pid")

DECLARE_CONSTANT_QSTRING(npcs_instantiators , "instantiators")
DECLARE_CONSTANT_QSTRING(npcs_inst_cluster , "cluster")
DECLARE_CONSTANT_QSTRING(npcs_inst_cluster_npc_sig , "npcSig")
DECLARE_CONSTANT_QSTRING(npcs_inst_cluster_name_mask , "nameMask")
DECLARE_CONSTANT_QSTRING(npcs_inst_cluster_population , "population")
DECLARE_CONSTANT_QSTRING(npcs_inst_cluster_selector , "selector")
DECLARE_CONSTANT_QSTRING(npcs_inst_data_src_ex , "dataSourcesEx")

DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filaments , "filaments")
DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filament_name_code , "nameCode")
DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filament_name_note , "nameNote")
DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filament_ninterv , "ninterv")
DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filament_wall_clock , "wallClock")
DECLARE_CONSTANT_QSTRING(npcs_inst_clstr_filament_sim_clock , "simClock")

//DECLARE_CONSTANT_QSTRING(npcs_nnpcsrvs , "nnpcsrvs")

DECLARE_CONSTANT_QSTRING(NPCB_PCKT_CMD , "cmd")
DECLARE_CONSTANT_QSTRING(NPCB_PCKT_PAYLOAD , "payload")
DECLARE_CONSTANT_QSTRING(NPCB_PCKT_RESPCODE , "respcode")

DECLARE_CONSTANT_QSTRING(NPCB_PCKT_NAME_CODE , "namecode")
DECLARE_CONSTANT_QSTRING(NPCB_PCKT_PID , "pid")
DECLARE_CONSTANT_QSTRING(NPCB_PCKT_TLSIG , "tlsig")

DECLARE_CONSTANT_QSTRING(nb_container_ptrs , "cntnr_ptrs")
DECLARE_CONSTANT_QSTRING(payload_grpsig , "grpsig")

DECLARE_CONSTANT_QSTRING(npc_prefix , "NPC_")
DECLARE_CONSTANT_QSTRING(npcb_prefix , "NPCS_")

DECLARE_CONSTANT_QSTRING(npc_player_func_name , "npc_play")
DECLARE_CONSTANT_QSTRING(npc_player_slice , "slice")
DECLARE_CONSTANT_QSTRING(npc_player_is_dynamic , "isDynamic")

DECLARE_CONSTANT_QSTRING(npcs_init_dto_grpsig , "grpsig")
DECLARE_CONSTANT_QSTRING(npcs_init_dto_profiles , "profiles")
DECLARE_CONSTANT_QSTRING(npcs_init_dto_namecode , "namecode")
DECLARE_CONSTANT_QSTRING(npcs_init_dto_pnt0 , "pnt0")
DECLARE_CONSTANT_QSTRING(npcs_init_dto_traj , "traj")

struct DataSourceExDto {

    QString colgrps;
    QString msgkey;
    QJsonValue datasrcdisplay;
    QJsonValue configdisplay;
    QJsonArray states;

    void from_json(QJsonObject jo) {
        colgrps = jo[aos::npc_data_src_colgrps].toString();
        msgkey = jo[aos::npc_data_src_msgkey].toString();
        datasrcdisplay = jo[aos::npc_ds_datasrc];
        configdisplay = jo[aos::npc_ds_config];
        states = jo[aos::npc_ds_states].toArray();
    }
    void to_json(QJsonObject& jo) {
        jo[aos::npc_data_src_colgrps] = colgrps;
        jo[aos::npc_data_src_msgkey] = msgkey;
        jo[aos::npc_ds_datasrc] = datasrcdisplay;
        jo[aos::npc_ds_config] = configdisplay;
        jo[aos::npc_ds_states] = states;
    }

};

enum NpcCoreStateTreeNodeType {

    NpcCoreStateTreeRoot = 0,
    NpcCoreStateTreeLeaf = 1
};


}

#endif // AOS_KERNEL_NPC_GLOBAL_H
