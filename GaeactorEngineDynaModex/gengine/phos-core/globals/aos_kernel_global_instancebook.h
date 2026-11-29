#ifndef AOS_KERNEL_INSTANCE_BOOK_GLOBAL_H
#define AOS_KERNEL_INSTANCE_BOOK_GLOBAL_H

#include <QString>
#include "aos_kernel_global_common.h"

namespace aos {

DECLARE_CONSTANT_QSTRING(insaosk_state0 , "states0")
DECLARE_CONSTANT_QSTRING(insaosk_num_of_insts , "nInsts")
DECLARE_CONSTANT_QSTRING(insaosk_kernel_path , "kernelPath")



const int aos_container_single_timeout = 3000; // ms

// Instance Book acceptable cmds
enum InstanceStage2InsBookCmd
{
    // InstanceStage to InstanceBook (IS2IB)
    ISTG2IB_CMD_INIT_BY_JSON = 0,                     //(ISTG2IB) init by json object
    ISTG2IB_CMD_INSTANTIATE_AOSKERNEL_CONTAINERS = 1, // instantiate aoskernel server containers
    ISTG2IB_CMD_INSTANTIATE_ALL = 2,                  // instantiate all

    // 增减实例数量
    ISTG2IB_CMD_APPEND_BY_JSON = 3,                   // append new instance by json
    ISTG2IB_CMD_DELETE_BY_IDSN = 4,                   // delete instance by idsn

    ISTG2IB_CMD_INSTANTIATE_ONE = 100,                // instantiate one

    ISTG2IB_CMD_BUILD_INSBOOK_INSTANTIATIONS_JSON = 105, // build insbook instantiations json object

    ISTG2IB_CMD_CALL_ALL_START_FUNC = 110,
    ISTG2IB_CMD_CALL_ALL_STOP_FUNC = 111,
    ISTG2IB_CMD_CALL_ALL_PAUSE_FUNC = 112,

    ISTG2IB_CMD_SET_SYNCTIMER_INTERVAL = 120,         // set synctimer interval
    ISTG2IB_CMD_SET_SIBLING_DETECTOR = 121,           // set sibling detector enable

    ISTG2IB_CMD_DUMP_AOSK_INST_DATA_BODY = 201,       // dump data body json to file
    ISTG2IB_CMD_DUMP_INSBOOK_JSON = 202,              // dump instance json

    ISTG2IB_CMD_LISTINS = 300,                        // list all instances
    ISTG2IB_CMD_LISTAOS = 301,                        // list all aos kernels avaiable
    ISTG2IB_CMD_POISON_ALL = 400,                     // poison all instances
    ISTG2IB_CMD_POISON_ONE = 401,                     // poison one instance

    ISTG2IB_CMD_PURGE_ALL_INSTANTIATIONS_INFO = 410,       // purge all instantiations

    ISTG2IB_CMD_QUIT = 9000,                          // kill instancebook
    ISTG2IB_CMD_UNDEFINED = 9999
};

// Instance Book to Kernel Instance cmd
enum InsBook2KernelInsCmd
{
    // InstanceStage to InstanceBook (IB2KINS)
    IB2KINS_CMD_INSTANTIATE_ALL = 2,                  // instantiate all
    IB2KINS_CMD_INSTANTIATE_ONE = 100,                // instantiate one

    IB2KINS_CMD_CALL_ALL_START_FUNC = 110,
    IB2KINS_CMD_CALL_ALL_STOP_FUNC = 111,
    IB2KINS_CMD_CALL_ALL_PAUSE_FUNC = 112,

    IB2KINS_CMD_DUMP_AOSK_INST_DATA_BODY = 201,       // dump data body json to file
    IB2KINS_CMD_DUMP_INSBOOK_JSON = 202,              // dump instance json

    IB2KINS_CMD_POISON_ALL = 400,                     // poison all instances
    IB2KINS_CMD_POISON_ONE = 401,                     // poison one instance


    IB2KINS_CMD_UNDEFINED = 9999
};

enum InstanceRespStatus
{
    // One Kernel Instnace Related Status
    INS_RESP_OK = 0,
    INS_RESP_HEARTBEAT = 200, // one instance heartbeat response
    INS_RESP_STARTED = 201,
    INS_RESP_STOPPED = 202,
    INS_RESP_PAUSED = 203,
    INS_RESP_AOSK_INST_DATA_BODY_DUMPED = 301,

    INS_RESP_IB_ALL_AOSKERNELS_POISONED = 400,
    INS_RESP_NO_FREE_INS = 500,
    INS_RESP_BAD = 502,

    // Instance Book Related Status
    IB_RESP_OK = 600,
    IB_RESP_INSBOOK_DATA_JSON = 601, // 当前InstanceBook中的数据全都转储返回
    IB_RESP_IB_HEARTBEAT = 620,      // instance book heartbeat, nth to do with a single instance heartbeat
    IB_RESP_ALL_INST_LISTED = 621,   // list of kernels instantiated
    IB_RESP_ALL_AOSK_LISTED = 622,   // list of aos kernels avaiable
    IB_RESP_IB_INITED_BY_JSON = 623, // instance book initialized by json
    IB_RESP_IB_AOSK_CONTAINER = 624, // instantiate aoskernel server containers
    IB_RESP_IB_SYNCTIMER_SET = 625,  // sync timer interval set
    IB_RESP_IB_APPEND_BY_JSON = 626, // instance book instance appended by json
    IB_RESP_IB_DELETE_BY_IDSN = 627, // instance book instance delete by idsn
    IB_RESP_IB_AOSK_CONTAINER_QTY_REMATCHED_REQUIRED_BY_CONNECTION = 630,
    IB_RESP_IB_AOSK_CONTAINER_QTY_REMATCHED_REQUIRED_BY_DISCONNECTION = 631,
    //    IB_RESP_IB_GET_IDNBR_ARRANGEMENT = 628,  // get idnbr arrangement map

    IB_RESP_IB_SIBLING_DETECTOR_ENABLED = 632, // sibling detector enabled
    IB_RESP_ALL_INSTANTIATED = 700,  // instantiate all performed
    IB_RESP_ONE_INSTANTIATED = 701,  // instantiate one
    IB_RESP_ALL_INSTANTIATIONS_PURGED = 702,        // instantiations purged
    IB_RESP_ALL_INSTANTIATIONS_PURGE_FAILED = 704,        // instantiations purge failed

    IB_RESP_INITIALIZATION_INSTANTIATIONS_STARTED = 710,
    IB_RESP_FINALIZATION_INSTANTIATIONS_STOPPED = 711,

    // resp undefined
    INS_RESP_UNDEFINED = 9999
};

enum KernelInstStatus
{
    INSSTA_FREE = 0,    // 空闲未实例化状态
    INSSTA_PENDING = 1, // 悬挂状态，已经发送了实例化的请求，但是尚未实例化状态
    INSSTA_TAKEN = 2,    // 收到了实例发送的heartbeat信号，正式设定为占用状态
    INSSTA_UNDEF = 9999  // 未定义状态
};

struct InstanceStatusName : public QMap<KernelInstStatus, QString>
{
    // map command string to command enum option
    InstanceStatusName()
    {
        operator[](INSSTA_FREE)    = "Free";
        operator[](INSSTA_PENDING) = "Pending";
        operator[](INSSTA_TAKEN)   = "Taken";
    }

    static QList<KernelInstStatus> list()
    {
        QList<KernelInstStatus> l;
        l << INSSTA_FREE
          << INSSTA_PENDING
          << INSSTA_TAKEN;
        return l;
    }
};
DECLARE_CONSTANT_STRUCT_TYPEDEF(InstanceStatusName , instance_status_to_name)

enum KernelFnwkConnOverallStatus {
    KNL_FNWK_CONN_ALL_OR_SOME_DISCONNECTED = 0,
    KNL_FNWK_CONN_DOMINANT_CONNECTED = 200,
    KNL_FNWK_CONN_RANDOMLY_CONNECTED = 201,
    KNL_FNWK_CONN_ALL_CONNECTED = 300
};

struct KernelFnwkConnOverallStatusHelper {

    static bool is_connected(KernelFnwkConnOverallStatus status) {
        return status == KNL_FNWK_CONN_DOMINANT_CONNECTED
               || status == KNL_FNWK_CONN_RANDOMLY_CONNECTED
               || status == KNL_FNWK_CONN_ALL_CONNECTED;
    }

};

enum KernelInstanceRunningLocation {

    KNL_IR_LOC_NTV    = 0,// kernel instance located natively as localhost
    KNL_IR_LOC_LAN    = 1,// kernel instance located in LAN, e.g. 192.168.x.x
    KNL_IR_LOC_WAN    = 2 // kernel instance located in WAN, i.e. using external IP address

};

struct KernelInstanceRunningLocationHelper : public QMap<KernelInstanceRunningLocation, QString>
{
    // map command string to command enum option
    KernelInstanceRunningLocationHelper()
    {
        operator[](KNL_IR_LOC_NTV)    = "LocalNative";
        operator[](KNL_IR_LOC_LAN)    = "LANRemote";
        operator[](KNL_IR_LOC_WAN)    = "WANRemote";
    }

    static QList<KernelInstanceRunningLocation> list()
    {
        QList<KernelInstanceRunningLocation> l;
        l << KNL_IR_LOC_NTV
          << KNL_IR_LOC_LAN
          << KNL_IR_LOC_WAN;
        return l;
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(KernelInstanceRunningLocationHelper , kernel_instance_running_location_helper)

enum KernelInfoHeartbeatStatus {

    KNL_INFO_HEARTBEAT_UNDEFINED = -1,
    KNL_INFO_HEARTBEAT_NOT_DETECTABLE = 0,
    KNL_INFO_HEARTBEAT_DETECTABLE = 1

};

struct KernelInfoHeartbeatStatusHelper {

    static bool is_heartbeat_well(KernelInfoHeartbeatStatus status) {
        return status == KNL_INFO_HEARTBEAT_DETECTABLE;
    }

};

//DECLARE_CONSTANT_QSTRING(REGISTRY_TOKEN_PREFIX , "RGTK_")

DECLARE_CONSTANT_QSTRING(INSTANCE_SIGNATURE , "signature")
DECLARE_CONSTANT_QSTRING(INSTANCE_PORTS , "ports")
DECLARE_CONSTANT_QSTRING(INSTANCE_RUNNING_PATH , "path")


DECLARE_CONSTANT_QSTRING(IBS_BASE_PORT , "basePort")
DECLARE_CONSTANT_QSTRING(IBS_MGMT_SERVICE_PORT , "mgmtServicePort")
DECLARE_CONSTANT_QSTRING(IBS_INST_SERVICE_PORT , "instServicePort")
DECLARE_CONSTANT_QSTRING(IBS_PRESERVED_PORTS , "preservedPorts")
DECLARE_CONSTANT_QSTRING(IBS_NUM_OF_THREADS , "numOfThreads")
DECLARE_CONSTANT_QSTRING(IBS_CLIENT_HEARTBAET_PERIOD , "instClientHeartbeatPeriod")
DECLARE_CONSTANT_QSTRING(IBS_CLIENT_RECONNECT_PERIOD , "instClientReconnectPeriod")

DECLARE_CONSTANT_QSTRING(PRESERVED_PORTS , "preservedPorts")

DECLARE_CONSTANT_QSTRING(IB_PCKT_CMD , "cmd")
DECLARE_CONSTANT_QSTRING(IB_PCKT_PAYLOAD , "payload")
DECLARE_CONSTANT_QSTRING(IB_PCKT_IDSN , "idsn")
DECLARE_CONSTANT_QSTRING(IB_PCKT_KS0 , "states0")
DECLARE_CONSTANT_QSTRING(IB_PCKT_KRNLMD , "knlmd")
DECLARE_CONSTANT_QSTRING(IB_PCKT_FREQ , "freq")
DECLARE_CONSTANT_QSTRING(IB_PCKT_FNWK_CONN_STATUS , "fnwkConnStatus")
DECLARE_CONSTANT_QSTRING(IB_PCKT_PHYS_HRBT_STATUS , "heartbeatStatus")
DECLARE_CONSTANT_QSTRING(IB_PCKT_KNL_KEY , "kkey")
DECLARE_CONSTANT_QSTRING(IB_PCKT_MSG , "msg")
DECLARE_CONSTANT_QSTRING(IB_PCKT_PATH , "path")
DECLARE_CONSTANT_QSTRING(IB_PCKT_RESPCODE , "respcode")
DECLARE_CONSTANT_QSTRING(IB_PCKT_TIMESTAMP , "timestamp")

DECLARE_CONSTANT_QSTRING(IB_PCKT_PAYLOAD_PID , "pid")

const quint16 INSTANCE_PORT_BAD_PORT = 0;
const quint16 INSTNACE_PORT_DEFAULT_PORT = 0;

DECLARE_CONSTANT_QSTRING(insbook_instantiations , "instantiations")
DECLARE_CONSTANT_QSTRING(insbook_insts_kernel_path , "kernelPath")
DECLARE_CONSTANT_QSTRING(insbook_insts_kernel_key , "kernelKey")
DECLARE_CONSTANT_QSTRING(insbook_insts_kernel_info , "kernelInfo")
DECLARE_CONSTANT_QSTRING(insbook_insts_kernel_cfgvardefs , "kernelCfgVarDefs")
DECLARE_CONSTANT_QSTRING(insbook_insts_insinfos , "insInfos")




}

#endif // AOS_KERNEL_INSTANCE_BOOK_GLOBAL_H
