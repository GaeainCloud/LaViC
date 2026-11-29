#ifndef GAEACTOR_PROCESS_MONITOR_H
#define GAEACTOR_PROCESS_MONITOR_H

#include <QObject>
#include <QMutex>
#include <chrono>
#include <string>
#include <unordered_map>
#include "datadefine.h"

#include "gaeactor_comm_udp.h"
#include "GaeaComm.h"
//#include "proto/protoc/CommStackFrameElement.pb.h"
#include "./proto/protoc/DebugInfo.pb.h"
#include "./proto/protoc/CustomTransInfo.pb.h"
#include "Hdf5SaveHandle.h"
namespace geactorprocessmonitor {

class GaeactorProcessMonitor : public QObject
{
    Q_OBJECT

public:
    static GaeactorProcessMonitor & getInstance();
    ~GaeactorProcessMonitor();
    void init();
    void send_custom_cmd_process_by_ecal(const QString &infotype, const QString &dst, const QString &content);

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


    void subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData);
    void subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData);
    void subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData);
    void subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData);
    void subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData);
    void subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData);
    void subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData);
    void subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData);

    void subscribe_Agent_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo *pData);
    void subscribe_Agent_location_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation *pData);


    void subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData);
    void subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData);

    void subscribe_frametext_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pData);


	void subscribe_debuginfos_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::DebugInfo::msg_Debug_Info_Array *pData);
    void subscribe_custom_info_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CustomTransInfo::msg_Agent_Trans_Array *pData);
    void setRunningFinished(bool newRunningFinished);

signals:
    void update_agentpos_sig(const UINT64 &agentid, const tagAgentPos& _tagAgentPos);
    void update_userdef_sig(const UINT64 &agentid, const tagUserDefs& data);
    void update_intervalvar_sig(const UINT64 &agentid, const tagIntervalVar& data);
    void close();
    void message_receive_callback(gaeactorcomm::SocketAddr& addr, const char* msg, UINT32 len);
    void update_sensingconnections_sig(gaeacomm::SensingConnection src);
    void update_targetinfomation_sig(gaeacomm::TargetInformationBase_ex src);
    void update_edgeinfomation_sig(gaeacomm::EdgeInformation src);
    void update_targethanding_sig(const TARGETHANDING_KEY& src);
    void update_agent_sig(const UINT64& src);
    void update_simparams_sig();
    void update_iffcode_sig(const std::string& src);
    void update_frametext_sig(const QString &agentIdSnd,
                              const QString &agentIdRcv,
                              const QString &cmmstkUsage,
                              const QString &engineKeyedName,
                              const QString &frameHexTxt,
                              const QString &frameHexTxtori);
    void update_debug_sig(const INT32& messagecode,
                          const UINT64& agentid,
                          const UINT64& timestamp,
                          const double &sim_time,
                          const QString& doeconfigsig,
                          const QString& doeinstsignature,
                          const QString& contentstr,
                          QHash<QString, QString> contentmap);
private slots:
    void initialize_hdf5_save_handle();
    void update_sensingconnections_slot(gaeacomm::SensingConnection src);
    void update_targetinfomation_slot(gaeacomm::TargetInformationBase_ex src);
    void update_edgeinfomation_slot(gaeacomm::EdgeInformation src);
    void update_targethanding_slot(const TARGETHANDING_KEY& src);
    void update_agent_slot(const UINT64& src);
    void update_simparams_slot();
    void update_iffcode_slot(const std::string& src);

    void update_frametext_slot(const QString &agentIdSnd,
                               const QString &agentIdRcv,
                               const QString &cmmstkUsage,
                               const QString &engineKeyedName,
                               const QString &frameHexTxt,
                               const QString &frameHexTxtori);
    void update_debug_slot_ex(msg::DebugInfo::msg_Debug_Info_Array *pdata);

    void dispatch_data(const msg::DebugInfo::msg_Debug_Info_Array *data);
private:
    GaeactorProcessMonitor(QObject *parent = nullptr);
    void deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata);
    bool should_record_snapshot(const std::string& record_key);
private:

    COMM_CHANNEL_INFO m_subscribe_channel_comm_stack_recv_from_commclusterservice;
    COMM_CHANNEL_INFO m_subscribe_channel_debug_infos;
    COMM_CHANNEL_INFO m_subscribe_custom_msg_channel;
    HDF5SaveHandle *m_pHDF5SaveHandle;
    gaeactorcomm::GaeactorCommUdp mudp;

    COMM_CHANNEL_INFO m_subscribe_process_status;

    COMM_CHANNEL_INFO m_subscribe_gaeactorhub_status;

    COMM_CHANNEL_INFO m_publish_channel_custom_cmd_info;
    std::atomic_bool m_bRunningFinished;
    QMutex m_agent_content_record_mutex;
    QMutex m_hdf5_save_handle_mutex;
    std::unordered_map<UINT64, std::unordered_map<std::string, std::string>> m_last_agent_content;
    QMutex m_snapshot_record_mutex;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> m_last_snapshot_record_time;
    long long m_debug_record_min_sample_interval_ms;
};
};
#endif // GAEACTOR_PROCESS_MONITOR_H
