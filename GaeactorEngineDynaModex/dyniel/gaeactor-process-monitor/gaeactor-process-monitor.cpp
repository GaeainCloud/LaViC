#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "gaeactor-process-monitor.h"
#include "runningmodeconfig.h"
#include <QStringList>
#include "settingsconfig.h"

#include "./proto/protoc/CommStackFrameElement.pb.h"
#include "./proto/protoc/ProcessTransInfo.pb.h"
#include "./proto/protoc/DebugInfo.pb.h"
#include <QDir>
#include "DataBaseSaveManager.h"
#include "loghelper.h"
#include "TaskFlowManager.h"



using namespace H5;
namespace geactorprocessmonitor {
GaeactorProcessMonitor &GaeactorProcessMonitor::getInstance()
{
    static GaeactorProcessMonitor gaeactorProcessMonitor;
    return gaeactorProcessMonitor;
}

GaeactorProcessMonitor::GaeactorProcessMonitor(QObject *parent)
    : QObject(parent)
    ,m_pHDF5SaveHandle(nullptr)
    ,m_bRunningFinished(false)
    ,m_debug_record_min_sample_interval_ms(1000)
{
    bool sample_interval_valid = false;
    const int configured_sample_interval = qEnvironmentVariableIntValue(
        "GAEACTOR_DEBUG_DB_MIN_SAMPLE_INTERVAL_MS", &sample_interval_valid);
    if(sample_interval_valid && configured_sample_interval > 0)
    {
        m_debug_record_min_sample_interval_ms = configured_sample_interval;
    }

    qRegisterMetaType<gaeacomm::SensingConnection>("gaeacomm::SensingConnection");
    qRegisterMetaType<gaeacomm::TargetInformationBase_ex>("gaeacomm::TargetInformationBase_ex");
    qRegisterMetaType<gaeacomm::EdgeInformation>("gaeacomm::EdgeInformation");
    qRegisterMetaType<TARGETHANDING_KEY>("TARGETHANDING_KEY");
    qRegisterMetaType<UINT64>("UINT64");
    qRegisterMetaType<INT32>("INT32");
    qRegisterMetaType<std::string>("std::string");
    qRegisterMetaType<QHash<QString, QString>>("QHash<QString, QString>");
    qRegisterMetaType<::msg::DebugInfo::msg_Debug_Info_Array>("::msg::DebugInfo::msg_Debug_Info_Array");

    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_gaeactorhub_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_publish_channel_custom_cmd_info = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_CMD_INFO_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&GaeactorProcessMonitor::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_gaeactorhub_status,std::bind(&GaeactorProcessMonitor::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));

#if 0
    QString localip = SettingsConfig::getInstance().gaeactor_hub_manager_localip();
    mudp.init(gaeactorcomm::GaeactorCommUdp::E_TYPE_SERVER, localip.toStdString(), 33769);
    std::cout<<" ip "<<localip.toStdString()<<" port "<<33769<<std::endl;
    mudp.set_callback(std::bind(&GaeactorProcessMonitor::message_receive_callback,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3),
                      std::bind(&GaeactorProcessMonitor::close,this));
    mudp.start();
#endif

//    init();
}

void GaeactorProcessMonitor::initialize_hdf5_save_handle()
{
    QMutexLocker locker(&m_hdf5_save_handle_mutex);
    if(m_pHDF5SaveHandle)
    {
        return;
    }

    const auto &running_mode = runningmode::RunningModeConfig::getInstance();
    if(!running_mode.get_USING_RECORD_HDF5_DATA()
        && !running_mode.get_USING_RECORD_HDF5_DATA_USERDEF()
        && !running_mode.get_USING_RECORD_HDF5_DATA_INERVALVAR()
        && !running_mode.get_USING_RECORD_HDF5_DATA_AGENTPOS())
    {
        return;
    }

    const QString base_log_dir = SettingsConfig::getInstance().get_base_log_dir().trimmed();
    if(base_log_dir.isEmpty())
    {
        std::cerr << "[GaeactorProcessMonitor] defer HDF5 initialization until base_log_dir is available"
                  << std::endl;
        return;
    }

    try
    {
        m_pHDF5SaveHandle = new HDF5SaveHandle(this);
        connect(this,&GaeactorProcessMonitor::update_agentpos_sig,m_pHDF5SaveHandle,&HDF5SaveHandle::update_agentpos_slot);
        connect(this,&GaeactorProcessMonitor::update_userdef_sig,m_pHDF5SaveHandle,&HDF5SaveHandle::update_userdef_slot);
        connect(this,&GaeactorProcessMonitor::update_intervalvar_sig,m_pHDF5SaveHandle,&HDF5SaveHandle::update_intervalvar_slot);
    }
    catch(const H5::Exception &exception)
    {
        m_pHDF5SaveHandle = nullptr;
        std::cerr << "[GaeactorProcessMonitor] HDF5 initialization failed; simulation will continue: "
                  << exception.getDetailMsg() << std::endl;
    }
    catch(const std::exception &exception)
    {
        m_pHDF5SaveHandle = nullptr;
        std::cerr << "[GaeactorProcessMonitor] HDF5 initialization failed; simulation will continue: "
                  << exception.what() << std::endl;
    }
}

bool GaeactorProcessMonitor::should_record_snapshot(const std::string &record_key)
{
    static const std::size_t MAX_TRACKED_SNAPSHOT_KEYS = 65536;
    const auto now = std::chrono::steady_clock::now();
    QMutexLocker locker(&m_snapshot_record_mutex);
    const auto previous = m_last_snapshot_record_time.find(record_key);
    if(previous != m_last_snapshot_record_time.end())
    {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - previous->second).count();
        if(elapsed < m_debug_record_min_sample_interval_ms)
        {
            return false;
        }
        previous->second = now;
        return true;
    }

    // 长时间运行中逻辑实体可能不断换号。缓存必须有上界；达到上界时淘汰最久未记录的键。
    if(m_last_snapshot_record_time.size() >= MAX_TRACKED_SNAPSHOT_KEYS)
    {
        auto oldest = m_last_snapshot_record_time.begin();
        for(auto it = m_last_snapshot_record_time.begin(); it != m_last_snapshot_record_time.end(); ++it)
        {
            if(it->second < oldest->second)
            {
                oldest = it;
            }
        }
        m_last_snapshot_record_time.erase(oldest);
    }
    m_last_snapshot_record_time.emplace(record_key, now);
    return true;
}

GaeactorProcessMonitor::~GaeactorProcessMonitor()
{
    if(m_pHDF5SaveHandle)
    {
        delete m_pHDF5SaveHandle;
    }
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_debug_infos);

        gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_custom_msg_channel);
    }

    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_gaeactorhub_status);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_custom_cmd_info);
}

void GaeactorProcessMonitor::send_custom_cmd_process_by_ecal(const QString &infotype, const QString &dst, const QString &content)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype",infotype);
    jsonobj.insert("src","gaeactorprocessmonitor");
    jsonobj.insert("dst",dst);
    jsonobj.insert("content",content);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    const std::string &pData = val.toStdString();
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_custom_cmd_info, pData);
//    std::stringstream ss;
//    std::cout<<" gaeactorprocessmonitor send_custom_cmd_process_by_ecal: "<<pData<<"\n";
//    TRACE_LOG_PRINT_EX2(ss);
//    std::cout<<ss.str();
}
void GaeactorProcessMonitor::init()
{
    initialize_hdf5_save_handle();

    connect(this,&GaeactorProcessMonitor::update_sensingconnections_sig,this,&GaeactorProcessMonitor::update_sensingconnections_slot);
    connect(this,&GaeactorProcessMonitor::update_targetinfomation_sig,this,&GaeactorProcessMonitor::update_targetinfomation_slot);
    connect(this,&GaeactorProcessMonitor::update_edgeinfomation_sig,this,&GaeactorProcessMonitor::update_edgeinfomation_slot);
    connect(this,&GaeactorProcessMonitor::update_targethanding_sig,this,&GaeactorProcessMonitor::update_targethanding_slot);
    connect(this,&GaeactorProcessMonitor::update_agent_sig,this,&GaeactorProcessMonitor::update_agent_slot);
    connect(this,&GaeactorProcessMonitor::update_simparams_sig,this,&GaeactorProcessMonitor::update_simparams_slot);
    connect(this,&GaeactorProcessMonitor::update_iffcode_sig,this,&GaeactorProcessMonitor::update_iffcode_slot);
    connect(this,&GaeactorProcessMonitor::update_frametext_sig,this,&GaeactorProcessMonitor::update_frametext_slot);

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SensingConnection_array>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
                                                                                                                                           std::bind(&GaeactorProcessMonitor::subscribe_updateSensingGraph_Array_callback,
                                                                                                                                                     this,
                                                                                                                                                     std::placeholders::_1,
                                                                                                                                                     std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetInformationBase_array>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
                                                                                                                                               std::bind(&GaeactorProcessMonitor::subscribe_updateTargetInfoList_Array_callback,
                                                                                                                                                         this,
                                                                                                                                                         std::placeholders::_1,
                                                                                                                                                         std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                         std::bind(&GaeactorProcessMonitor::subscribe_updateEdgeInfoList_Array_callback,
                                                                                                                                                   this,
                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                   std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str(),
                                                                                                                                                          std::bind(&GaeactorProcessMonitor::subscribe_TargetHandingInformation_content_Array_callback,
                                                                                                                                                                    this,
                                                                                                                                                                    std::placeholders::_1,
                                                                                                                                                                    std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str(),
                                                                                                                                                               std::bind(&GaeactorProcessMonitor::subscribe_TargetHandingInformation_threatstatus_Array_callback,
                                                                                                                                                                         this,
                                                                                                                                                                         std::placeholders::_1,
                                                                                                                                                                         std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str(),
                                                                                                                                                             std::bind(&GaeactorProcessMonitor::subscribe_TargetHandingInformation_agentdetect_Array_callback,
                                                                                                                                                                       this,
                                                                                                                                                                       std::placeholders::_1,
                                                                                                                                                                       std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                                                                              std::bind(&GaeactorProcessMonitor::subscribe_TargetHandingInformation_followagent_Array_callback,
                                                                                                                                                                        this,
                                                                                                                                                                        std::placeholders::_1,
                                                                                                                                                                        std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str(),
                                                                                                                                                                  std::bind(&GaeactorProcessMonitor::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback,
                                                                                                                                                                            this,
                                                                                                                                                                            std::placeholders::_1,
                                                                                                                                                                            std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                         std::bind(&GaeactorProcessMonitor::subscribe_updateEdgeInfoList_Array_callback,
                                                                                                                                                   this,
                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                   std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentInfo_array>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str(),
                                                                                                                                   std::bind(&GaeactorProcessMonitor::subscribe_Agent_content_Array_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentLocation_array>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str(),
                                                                                                                                       std::bind(&GaeactorProcessMonitor::subscribe_Agent_location_Array_callback,
                                                                                                                                                 this,
                                                                                                                                                 std::placeholders::_1,
                                                                                                                                                 std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SimParams>(E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_SIMPARAMS_STR).c_str(),
                                                                                                                             std::bind(&GaeactorProcessMonitor::subscribe_Simparams_callback,
                                                                                                                                       this,
                                                                                                                                       std::placeholders::_1,
                                                                                                                                       std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_Iffcode>(E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_IFFCODE_STR).c_str(),
                                                                                                                           std::bind(&GaeactorProcessMonitor::subscribe_Iffcode_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));


        m_subscribe_channel_comm_stack_recv_from_commclusterservice = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(SettingsConfig::getInstance().getTopicChannelFormat(COMMCLUSTERSVICE_TO_GAEACTOR_HUB_TOPIC).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(m_subscribe_channel_comm_stack_recv_from_commclusterservice,
                                                                                                                                            std::bind(&GaeactorProcessMonitor::subscribe_frametext_callback,
                                                                                                                                                      this,
                                                                                                                                                      std::placeholders::_1,
                                                                                                                                                      std::placeholders::_2));

        m_subscribe_channel_debug_infos = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::DebugInfo::msg_Debug_Info_Array>(SettingsConfig::getInstance().getTopicChannelFormat("debug_info").c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::DebugInfo::msg_Debug_Info_Array>(m_subscribe_channel_debug_infos,
                                                                                                                     std::bind(&GaeactorProcessMonitor::subscribe_debuginfos_callback,
                                                                                                                               this,
                                                                                                                               std::placeholders::_1,
                                                                                                                               std::placeholders::_2));

        m_subscribe_custom_msg_channel = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CustomTransInfo::msg_Agent_Trans_Array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_PUBLISH_CUSTOM_INFO_STR).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CustomTransInfo::msg_Agent_Trans_Array>(m_subscribe_custom_msg_channel,
                                                                                                                            std::bind(&GaeactorProcessMonitor::subscribe_custom_info_callback,
                                                                                                                                      this,
                                                                                                                                      std::placeholders::_1,
                                                                                                                                      std::placeholders::_2));
    }
}



void GaeactorProcessMonitor::subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData)
{
    ::msg::ProcessTransInfo::msg_SensingConnection_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateSensingGraph_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void GaeactorProcessMonitor::subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateTargetInfoList_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void GaeactorProcessMonitor::subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData)
{
    ::msg::ProcessTransInfo::msg_EdgeInformation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_updateEdgeInfoList_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_content_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_followagent_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}


void GaeactorProcessMonitor::subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentInfo_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentInfo_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_Agent_content_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }

}

void GaeactorProcessMonitor::subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentLocation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentLocation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->array_elements_size(); i++)
        {
            this->subscribe_Agent_location_callback(channel_info, pmsg->mutable_array_elements(i));
        }
    }
}

void GaeactorProcessMonitor::subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData)
{
    //    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateSensingGraph_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_SensingConnection *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection *>(pData);
    if(pmsg && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        const std::string record_key = "sensing:" + std::to_string(pmsg->agnt_aid_()) + ":" +
            std::to_string(pmsg->agnt_bid_()) + ":" + std::to_string(pmsg->modsig_()) + ":" +
            std::to_string(pmsg->fldmd_id_()) + ":" + std::to_string(pmsg->sndrcv_());
        if(!should_record_snapshot(record_key))
        {
            return;
        }
        gaeacomm::SensingConnection src;
        gaeacomm::GaeaComm::getInstance().conn_channel().SensingConnectionDeSerializeProto(src,pmsg);
        emit update_sensingconnections_sig(src);
    }

}

void GaeactorProcessMonitor::subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateTargetInfoList_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_TargetInformationBase *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase *>(pData);

    if(pmsg && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        const std::string record_key = "target:" + std::to_string(pmsg->target_index_()) + ":" +
            std::to_string(pmsg->sensor_modsig_id_()) + ":" + std::to_string(pmsg->sensor_route_id_()) + ":" +
            std::to_string(pmsg->agent_bid());
        if(!should_record_snapshot(record_key))
        {
            return;
        }
        gaeacomm::TargetInformationBase_ex src;
        gaeacomm::GaeaComm::getInstance().conn_channel().TargetInformationBase_exDeSerializeProto(src,pmsg);
        emit update_targetinfomation_sig(src);
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->target_index_(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_content_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_followagent_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void GaeactorProcessMonitor::subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateEdgeInfoList_callback(channel_info, pData);

    ::msg::ProcessTransInfo::msg_EdgeInformation *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation *>(pData);

    if(pmsg && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        const std::string record_key = "edge:" + std::to_string(pmsg->n1()) + ":" +
            std::to_string(pmsg->n2()) + ":" + std::to_string(pmsg->tmplmodsig()) + ":" +
            std::to_string(pmsg->modsig_id());
        if(!should_record_snapshot(record_key))
        {
            return;
        }
        gaeacomm::EdgeInformation src;
        gaeacomm::GaeaComm::getInstance().conn_channel().EdgeInformationDeSerializeProto(src,pmsg);
        emit update_edgeinfomation_sig(src);
    }
}

void GaeactorProcessMonitor::subscribe_Agent_content_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentInfo *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_content_callback(channel_info, pData);
    if(pData && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        // AgentInfo 是按 datatype/datakey 发布的局部内容。上游会周期性重发相同键值，
        // 只有键值真正变化时才需要重新保存完整 Agent 快照。
        const std::string content_key = std::to_string(pData->datatype()) + "\x1f" + pData->datakey();
        bool content_changed = false;
        {
            QMutexLocker locker(&m_agent_content_record_mutex);
            auto& agent_content = m_last_agent_content[pData->agntid_()];
            const auto previous = agent_content.find(content_key);
            if(previous == agent_content.end() || previous->second != pData->datacontent())
            {
                agent_content[content_key] = pData->datacontent();
                content_changed = true;
            }
        }
        if(content_changed && should_record_snapshot("agent:" + std::to_string(pData->agntid_())))
        {
            emit update_agent_sig(pData->agntid_());
        }
    }
}

void GaeactorProcessMonitor::subscribe_Agent_location_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentLocation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_location_callback(channel_info, pData);
}

void GaeactorProcessMonitor::subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Simparams_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        if(should_record_snapshot("simparams"))
        {
            emit update_simparams_sig();
        }
    }
}

void GaeactorProcessMonitor::subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Iffcode_callback(channel_info, pData);
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        emit update_iffcode_sig(pData->iffcode());
    }
}

void GaeactorProcessMonitor::subscribe_frametext_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pData)
{
    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
    {
        ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pmsg_CommStackFrameElement_Array = const_cast<msg::CommStackFrameElement::msg_CommStackFrameElement_Array *>(pData);
        if(pmsg_CommStackFrameElement_Array)
        {
            for(int j = 0; j < pmsg_CommStackFrameElement_Array->commstackframeelements_size(); j++)
            {
                ::msg::CommStackFrameElement::msg_CommStackFrameElement *pmsg_CommStackFrameElement = pmsg_CommStackFrameElement_Array->mutable_commstackframeelements(j);

                if(pmsg_CommStackFrameElement)
                {

                    //            std::cout<<"recv comm stack recv "<<pmsg_CommStackFrameElement->fromagentid() <<" "<< pmsg_CommStackFrameElement->fromusage()<<" "<<pmsg_CommStackFrameElement->engine_keyed_name()<<std::endl;

                    for(int i = 0; i < pmsg_CommStackFrameElement->toagentid_tousages_size(); i++)
                    {
                        //std::cout<<"+++"<<pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid() <<" "<< pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()<<std::endl;

                        ///////////////////////////////////////////////////////////////////////////////////////
                        QByteArray ba;
                        ba.resize(pmsg_CommStackFrameElement->ref_bits_size() / 8);
                        for (int i = 0; i < ba.size(); i++)
                        {
                            ba[i] = 0;
                            for (int j = 0; j < 8; j++)
                            {
                                ba[i] = ba[i] | (pmsg_CommStackFrameElement->ref_bits().Get(i * 8 + j) << j);
                            }
                        }
                        QString cmmstkUsage = QString::fromStdString(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages());
                        QString engineKeyedName = QString::fromStdString(pmsg_CommStackFrameElement->engine_keyed_name());

                        QString frameHexTxt = ba.toHex();
                        QString frameHexTxtori = QString::fromStdString(pmsg_CommStackFrameElement->framehextxt());
                        //                if(ba.isEmpty())
                        {
                            if(cmmstkUsage == "Iff_request" || cmmstkUsage == "Iff_response")
                            {
                                frameHexTxt = frameHexTxtori;
                            }
                        }
                        ///////////////////////////////////////////////////////////////////////////////////////
                        emit update_frametext_sig(QString::number(pmsg_CommStackFrameElement->fromagentid()),
                                                  QString::number(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->toagentid()),
                                                  QString::fromStdString(pmsg_CommStackFrameElement->mutable_toagentid_tousages(i)->tousages()),
                                                  QString::fromStdString(pmsg_CommStackFrameElement->engine_keyed_name()),
                                                  frameHexTxt,
                                                  frameHexTxtori);
                    }
                }
            }
        }
    }
}


void GaeactorProcessMonitor::subscribe_debuginfos_callback(const COMM_CHANNEL_INFO &channel_info, const msg::DebugInfo::msg_Debug_Info_Array *pData)
{
    ::msg::DebugInfo::msg_Debug_Info_Array *pmsg_debug_Array = const_cast<::msg::DebugInfo::msg_Debug_Info_Array *>(pData);
    if(pmsg_debug_Array)
    {
#if 0
        auto deal=[&](::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info)
        {
            if(pmsg_Debug_Info)
            {
                const msg::DebugInfo::msg_Debug_Info &pData = *pmsg_Debug_Info;
                INT32 messagecode=pData.messagecode();
                UINT64 agentid = pData.agentid();


                UINT64 timestamp = pData.timestamp();
                QString doeconfigsig = QString::fromStdString(pData.doeconfigsig());
                QString doeinstsignature = QString::fromStdString(pData.doeinstsignature());
                double sim_time = pData.sim_time();


                switch (messagecode) {
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
                {
                    QString contentstr;
                    std::unordered_map<std::string, double> dvals;
                    std::unordered_map<std::string, std::string> svals;
                    for(int j = 0; j < pData.elements_array().elements_size(); j++)
                    {
                        const ::msg::DebugInfo::msg_Debug_Element &pmsg_Debug_Element = pData.elements_array().elements(j);
                        ::msg::DebugInfo::E_DEBUG_DATATYPE datatype = pmsg_Debug_Element.datatype();
                        std::string dataname = pmsg_Debug_Element.dataname();
                        switch(datatype)
                        {
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_INTEGER:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.int_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.double_value());
                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.double_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.string_value()));
                            svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.binary_data()));
                            svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRINGS:
                        {
                            QString strlist;
                            for(int k = 0; k < pmsg_Debug_Element.stringlist_value().list_value_size(); k++)
                            {
                                strlist+=  QString("%1 ").arg(QString::fromStdString(pmsg_Debug_Element.stringlist_value().list_value(k)));
                            }
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(strlist);
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_POSITION:
                        {
                            QString strlist;
                            strlist=  QString("x:%1 y:%2 z:%3 simtime:%4 ").arg(QString::number(pmsg_Debug_Element.position_val().x()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().y()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().z()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().sim_time()));

                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(strlist);
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));

                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_LOCATION:
                        {
                            QString strlist;
                            strlist=  QString("lon:%1 lat:%2 hgt:%3 ref:%4 simtime:%5 ").arg(QString::number(pmsg_Debug_Element.location_val().lon()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().lat()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().hgt()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().ref()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().sim_time()));
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(strlist);
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_WAYPOINTS:
                        {
                            //                    contentstr += QString("%1 : %2  ").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                        }
                        break;
                        default:break;
                        }
                    }

                    if(messagecode == ::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR)
                    {

                            tagUserDefs _tagUserDefs;
                            memset(_tagUserDefs.doeconfigsig,0, sizeof(_tagUserDefs.doeconfigsig));
                            memset(_tagUserDefs.doeinstsignature,0, sizeof(_tagUserDefs.doeinstsignature));
                            _tagUserDefs.messagecode = pData.messagecode();
                            _tagUserDefs.agentid = pData.agentid();
                            _tagUserDefs.timestamp =  pData.timestamp();
                            memcpy_s(_tagUserDefs.doeconfigsig, sizeof(_tagUserDefs.doeconfigsig), pData.doeconfigsig().c_str(), pData.doeconfigsig().size());
                            memcpy_s(_tagUserDefs.doeinstsignature, sizeof(_tagUserDefs.doeinstsignature), pData.doeinstsignature().c_str(), pData.doeinstsignature().size());
                            _tagUserDefs.sim_time= pData.sim_time();
                            _tagUserDefs.userdefs_content = contentstr.toStdString();
                            if(m_pHDF5SaveHandle)
                            {
                                //                            m_pHDF5SaveHandle->update_userdef_slot(agentid, _tagUserDefs);
                            }
                            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////


                    }
                    else
                    {
                            tagIntervalVar _tagIntervalVar;

                            memset(&_tagIntervalVar,0, sizeof(_tagIntervalVar));

                            _tagIntervalVar.messagecode = pData.messagecode();
                            _tagIntervalVar.agentid = pData.agentid();
                            _tagIntervalVar.timestamp =  pData.timestamp();
                            memcpy_s(_tagIntervalVar.doeconfigsig, sizeof(_tagIntervalVar.doeconfigsig), pData.doeconfigsig().c_str(), pData.doeconfigsig().size());
                            memcpy_s(_tagIntervalVar.doeinstsignature, sizeof(_tagIntervalVar.doeinstsignature), pData.doeinstsignature().c_str(), pData.doeinstsignature().size());
                            _tagIntervalVar.sim_time= pData.sim_time();

                            _tagIntervalVar.fbb_alon=dvals.at("fbb_alon");
                            _tagIntervalVar.fbb_alat=dvals.at("fbb_alat");
                            _tagIntervalVar.fbb_ahgt=dvals.at("fbb_ahgt");
                            _tagIntervalVar.fbb_abdist=dvals.at("fbb_abdist");
                            _tagIntervalVar.fbb_aref=QString::fromStdString(svals.at("fbb_aref")).toInt();
                            _tagIntervalVar.fbb_asimtime=dvals.at("fbb_asimtime");
                            _tagIntervalVar.fbb_aid=QString::fromStdString(svals.at("fbb_aid")).toULongLong();
                            _tagIntervalVar.fbb_usage= (UINT8)QString::fromStdString(svals.at("fbb_usage")).toUInt();
                            _tagIntervalVar.fbb_modsig= QString::fromStdString(svals.at("fbb_modsig")).toULongLong();
                            _tagIntervalVar.fbb_field=QString::fromStdString(svals.at("fbb_field")).toInt();

                            _tagIntervalVar.fbb_poi_key=QString::fromStdString(svals.at("fbb_poi_key")).toULongLong();
                            _tagIntervalVar.fbb_bid=QString::fromStdString(svals.at("fbb_bid")).toULongLong();

                            _tagIntervalVar.fbb_blon=dvals.at("fbb_blon");
                            _tagIntervalVar.fbb_blat=dvals.at("fbb_blat");
                            _tagIntervalVar.fbb_bhgt=dvals.at("fbb_bhgt");
                            _tagIntervalVar.fbb_bref=QString::fromStdString(svals.at("fbb_bref")).toInt();
                            _tagIntervalVar.fbb_bsimtime=dvals.at("fbb_bsimtime");

                            _tagIntervalVar.fbb_event_type=dvals.at("fbb_event_type");
                            _tagIntervalVar.fbb_event_timestamp=dvals.at("fbb_event_timestamp");

                            _tagIntervalVar.fbb_a_sensingid=QString::fromStdString(svals.at("fbb_a_sensingid")).toULongLong(),

                                _tagIntervalVar.fbb_self_id=QString::fromStdString(svals.at("fbb_self_id")).toULongLong();


                            memcpy_s(_tagIntervalVar.fbb_self_iffcode, sizeof(_tagIntervalVar.fbb_self_iffcode), svals.at("fbb_self_iffcode").c_str(), svals.at("fbb_self_iffcode").size());
                            memcpy_s(_tagIntervalVar.fbb_a_iffcode, sizeof(_tagIntervalVar.fbb_a_iffcode), svals.at("fbb_a_iffcode").c_str(), svals.at("fbb_a_iffcode").size());
                            memcpy_s(_tagIntervalVar.fbb_b_iffcode, sizeof(_tagIntervalVar.fbb_b_iffcode), svals.at("fbb_b_iffcode").c_str(), svals.at("fbb_b_iffcode").size());

                            _tagIntervalVar.fbb_sensorulidType=dvals.at("fbb_sensorulidType");
                            _tagIntervalVar.fbb_entityulidType= dvals.at("fbb_entityulidType");
                            if(m_pHDF5SaveHandle)
                            {
                            //                            m_pHDF5SaveHandle->update_intervalvar_slot(agentid, _tagIntervalVar);
                            }
                    }
                }
                break;
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS:
                {
                    QString strismissionable;
                    switch(pData.agent_pos().ismissionable())
                    {
                    case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE:strismissionable = "enable";break;
                    case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE:strismissionable = "disable";break;
                    default:strismissionable = "unkown";break;
                    }

                    QString strisnavigating;
                    switch(pData.agent_pos().isnavigating())
                    {
                    case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE:strisnavigating = "enable";break;
                    case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE:strisnavigating = "disable";break;
                    default:strisnavigating = "unkown";break;
                    }

                    QString working_lifespan_status;
                    switch(pData.agent_pos().working_lifespan_status())
                    {
                    case 1:working_lifespan_status = "AgentLifeSpanWorking";break;
                    case 2:working_lifespan_status = "AgentLifeSpanExited";break;
                    case 3:working_lifespan_status = "AgentLifeSpanInValid";break;
                    default:working_lifespan_status = "unkown";break;
                    }

                    QString clear_lifespan_status;
                    switch(pData.agent_pos().clear_lifespan_status())
                    {
                    case 0:clear_lifespan_status = "E_LIFESPAN_STATUS_VALID";break;
                    case 1:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID_STOP_STEP";break;
                    case 2:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES";break;
                    case 3:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID";break;
                    default:clear_lifespan_status = "unkown";break;
                    }

                    tagAgentPos _tagAgentPos;

                    memset(&_tagAgentPos,0, sizeof(_tagAgentPos));

                    _tagAgentPos.messagecode=pData.messagecode();
                    _tagAgentPos. agentid=pData.agentid();
                    _tagAgentPos. timestamp=pData.timestamp();
                    memcpy_s(_tagAgentPos.doeconfigsig, sizeof(_tagAgentPos.doeconfigsig), pData.doeconfigsig().c_str(), pData.doeconfigsig().size());
                    memcpy_s(_tagAgentPos.doeinstsignature, sizeof(_tagAgentPos.doeinstsignature), pData.doeinstsignature().c_str(), pData.doeinstsignature().size());
                    memcpy_s(_tagAgentPos.agentkeyword, sizeof(_tagAgentPos.agentkeyword), pData.agent_pos().agentkeyword().c_str(), pData.agent_pos().agentkeyword().size());
                    _tagAgentPos.sim_time = pData.sim_time();
                    _tagAgentPos.time_step = pData.agent_pos().time_step();
                    _tagAgentPos.path_length = pData.agent_pos().path_length();
                    _tagAgentPos.longitude = pData.agent_pos().longitude();
                    _tagAgentPos.latitude = pData.agent_pos().latitude();
                    _tagAgentPos.amsl = pData.agent_pos().amsl();
                    _tagAgentPos.ref = pData.agent_pos().ref();
                    _tagAgentPos.roll = pData.agent_pos().roll();
                    _tagAgentPos.pitch = pData.agent_pos().pitch();
                    _tagAgentPos.yaw = pData.agent_pos().yaw();
                    _tagAgentPos.speed = pData.agent_pos().speed();

                    _tagAgentPos.missionable = (INT32)pData.agent_pos().ismissionable();
                    _tagAgentPos.isnavigating = (INT32)pData.agent_pos().isnavigating();
                    _tagAgentPos.working_AgentLifeSpanstatus = (INT32)pData.agent_pos().working_lifespan_status();
                    _tagAgentPos.clear_AgentLifeSpanstatus = (INT32)pData.agent_pos().clear_lifespan_status();
                    _tagAgentPos.parentagentid = pData.agent_pos().parent();
                    if(m_pHDF5SaveHandle)
                    {
                        m_pHDF5SaveHandle->update_agentpos_slot(agentid, _tagAgentPos);
                    }
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
                break;
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_SENSOR:
                {
                }
                break;
                default:
                    break;
                }
            }
        };

        tbb::parallel_for(tbb::blocked_range<size_t>(0, pmsg_debug_Array->debug_info_size()),
                          [&](const tbb::blocked_range<size_t>& r) {
                              for (size_t index = r.begin(); index != r.end(); ++index)
                              {
                                  ::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info = pmsg_debug_Array->mutable_debug_info(index);
                                  deal(pmsg_Debug_Info);
                              }
                          });
#else
        update_debug_slot_ex(pmsg_debug_Array);
#endif
    }
}

void GaeactorProcessMonitor::subscribe_custom_info_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CustomTransInfo::msg_Agent_Trans_Array *pData)
{
    if(pData == nullptr)
    {
        return;
    }
    if(pData->messagecode() == ::msg::CustomTransInfo::E_MESSAGE_CODE_TARGET_INFO)
    {
        for(int i = 0; i < pData->elements_size();i++)
        {
            const ::msg::CustomTransInfo::msg_Trans_Element &_msg_Trans_Element = pData->elements(i);
            if(_msg_Trans_Element.datatype() == ::msg::CustomTransInfo::E_DATATYPE_DOUBLE_TWO_DIMENSINAL_ARRAY)
            {
                for(int q = 0; q < _msg_Trans_Element.arraycontent().two_dimensional_array().two_dimensional_array_size(); q++)
                {
                    const ::msg::CustomTransInfo::msg_Trans_Two_Dimensional_Array & two_dimensional_array = _msg_Trans_Element.arraycontent().two_dimensional_array().two_dimensional_array(q);

                    {
                        tagRaderParamsItem _tagRaderParamsItem;
                        _tagRaderParamsItem.agentid = QString::fromStdString(_msg_Trans_Element.arraycontent().agentid()).toULongLong();
                        _tagRaderParamsItem.sensingmod_sig = QString::fromStdString(_msg_Trans_Element.arraycontent().sensingmod_sig()).toULongLong();
                        _tagRaderParamsItem.transtargetid = _msg_Trans_Element.arraycontent().transtargetid();
                        _tagRaderParamsItem.packindex = _msg_Trans_Element.arraycontent().packindex();
                        _tagRaderParamsItem.sigture = i;

                        QJsonArray keyjsarray;
                        for(int j = 0; j < two_dimensional_array.values_size();j++)
                        {
                            auto &frame = two_dimensional_array.values(j);
                            keyjsarray.push_back(frame.key());
                        }
                        _tagRaderParamsItem.key_array_json = aos::AosKernelCommon::json_array_to_string(keyjsarray).toStdString();
                        DataBaseSaveManager::getInstance().save_rader_params_to_db(std::move(_tagRaderParamsItem));
                    }

                    for(int j = 0; j < two_dimensional_array.msg_trans_one_dimensional_array_values_desc_size();j++)
                    {
                        tagRaderParamsItem _tagRaderParamsItem;
                        _tagRaderParamsItem.sigture = i;
                        auto &info = two_dimensional_array.msg_trans_one_dimensional_array_values_desc(j);
                        _tagRaderParamsItem.contentname = info;
                        QJsonArray valuejsarray;

                        for(int n = 0; n < two_dimensional_array.values_size();n++)
                        {
                            auto &frame = two_dimensional_array.values(n);
                            if(two_dimensional_array.msg_trans_one_dimensional_array_values_desc_size() == frame.values_size())
                            {
                                auto frame_value = frame.values(j);
                                valuejsarray.push_back(frame_value);
                            }
                        }
                        _tagRaderParamsItem.contents_array_json = aos::AosKernelCommon::json_array_to_string(valuejsarray).toStdString();
                        DataBaseSaveManager::getInstance().save_rader_params_to_db(std::move(_tagRaderParamsItem));
                    }
                }
            }
        }
    }
}

void GaeactorProcessMonitor::update_sensingconnections_slot(gaeacomm::SensingConnection src)
{
    DataBaseSaveManager::getInstance().save_updateSensingGraph_to_db(std::move(src));
}

void GaeactorProcessMonitor::update_targetinfomation_slot(gaeacomm::TargetInformationBase_ex src)
{
    DataBaseSaveManager::getInstance().save_targetinfomation_to_db(std::move(src));

}

void GaeactorProcessMonitor::update_edgeinfomation_slot(gaeacomm::EdgeInformation src)
{
    DataBaseSaveManager::getInstance().save_edgeinfomation_to_db(std::move(src));
}

void GaeactorProcessMonitor::update_targethanding_slot(const TARGETHANDING_KEY &src)
{
    std::vector<TARGETHANDING_KEY> querytargethandingids;
    querytargethandingids.push_back(src);
    gaeacomm::TARGETHANDING_INFOS target_handings = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_handleinfos(querytargethandingids);
    if(!target_handings.empty())
    {
        auto target_handings_itor = target_handings.begin();
        while(target_handings_itor != target_handings.end())
        {
            gaeacomm::targethandinghandleinfo & info = target_handings_itor->second;


            tag_db_targethandinghandleinfo _item;
            _item.target_index = target_handings_itor->first.target_index;
            _item.fusion_id = target_handings_itor->first.fusion_id;
            _item.bvalid = info.bvalid;

            _item.rt_target_lon_ = std::get<0>(info.location).rt_target_lon_;
            _item.rt_target_lat_ = std::get<0>(info.location).rt_target_lat_;
            _item.rt_target_hgt_ = std::get<0>(info.location).rt_target_hgt_;
            _item.rt_target_ref_ = std::get<0>(info.location).rt_target_ref_;
            _item.rt_target_sim_timestamp = std::get<0>(info.location).rt_target_sim_timestamp;
            _item.speed = std::get<0>(info.location).speed;
            _item.roll = std::get<0>(info.location).roll;
            _item.pitch = std::get<0>(info.location).pitch;
            _item.azimuth = std::get<0>(info.location).azimuth;
            _item.locationbvalid_ = std::get<0>(info.location).bvalid_;
            _item.locationbvalid_ex = std::get<1>(info.location);

            _item.threatstatus_str = std::get<0>(info.threatstatus);
            _item.threatstatus_code = std::get<1>(info.threatstatus);
            _item.threatstatus_valid = std::get<2>(info.threatstatus);


            QString followagentsstr;

            for(auto itor = info.followagents.begin(); itor != info.followagents.end(); itor++)
            {
                followagentsstr += QString("id:%1 bvalid:%2\n").arg(itor->first).arg(itor->second);
            }
            _item.followagentsstr = followagentsstr.toStdString();

            QString agentdetectstr;

            for(auto itor = info.agentdetects.begin(); itor != info.agentdetects.end(); itor++)
            {
                agentdetectstr += QString("id:%1 iffcode:%2 bvalid:%3\n").arg(itor->first).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.agentdetectstr = agentdetectstr.toStdString();

            QString cognitivepluginsstr;

            for(auto itor = info.cognitiveplugins.begin(); itor != info.cognitiveplugins.end(); itor++)
            {
                cognitivepluginsstr += QString("pluginname:%1 pluginreason:%2 bvalid:%3\n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.cognitivepluginsstr = cognitivepluginsstr.toStdString();
            DataBaseSaveManager::getInstance().save_targethanding_to_db(std::move(_item));
            target_handings_itor++;
        }
    }
}

void GaeactorProcessMonitor::update_agent_slot(const UINT64 &src)
{
    std::optional<gaeacomm::agentinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_info(src);

    //    std::optional<gaeacomm::LocationInformationBase> location = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_location(src);
    if(_agent.has_value() /*&& location.has_value()*/)
    {
        gaeacomm::agentinfo& agentinfo = _agent.value();

        tag_db_agentinfo _item;
        _item.agentid = src;
        _item.iffcode = agentinfo.iffcode;

        QString modsig_infos;

        for(auto itor = agentinfo.modsig_infos.begin(); itor != agentinfo.modsig_infos.end(); itor++)
        {
            modsig_infos += QString("id:%1 val:%2\n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(std::get<0>(itor->second)));
        }
        _item.modsig_infos = modsig_infos.toStdString();

        QString modsig_field_infos;

        for(auto itor = agentinfo.modsig_field_infos.begin(); itor != agentinfo.modsig_field_infos.end(); itor++)
        {
            modsig_field_infos+= QString("id:%1 val:%2 n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.modsig_field_infos = modsig_field_infos.toStdString();

        _item.patterndata = std::move(agentinfo.patterndata);
        _item.agentdata = std::move(agentinfo.agentdata);
        _item.commstackconfig = std::move(agentinfo.commstackconfig);

        QString _childs;

        for(auto itor = agentinfo.m_childs.begin(); itor != agentinfo.m_childs.end(); itor++)
        {
            _childs+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item._childs = _childs.toStdString();


        QString _parents;

        for(auto itor = agentinfo.m_parents.begin(); itor != agentinfo.m_parents.end(); itor++)
        {
            _parents+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item._parents = _parents.toStdString();

        DataBaseSaveManager::getInstance().save_agent_to_db(std::move(_item));
    }
}

void GaeactorProcessMonitor::update_simparams_slot()
{
    auto simparam_ = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();

    tag_db_simparam _item{
        0,
        simparam_.step_speed,
        simparam_.step_dt,
        simparam_.step_interval,
        simparam_.step_freq,
        simparam_.one_second_sim_step_second,
        simparam_.utc_timestamp_begin,
        simparam_.utc_timestamp_cur,
        simparam_.physics_timestamp,
        simparam_.sim_timestamp,
    };

    DataBaseSaveManager::getInstance().save_simparam_to_db(std::move(_item));
}

void GaeactorProcessMonitor::update_iffcode_slot(const std::string& src)
{

    std::optional<gaeacomm::iffcodeinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(src);
    if(_agent.has_value())
    {
        gaeacomm::iffcodeinfo& iffcodeinfo = _agent.value();

        tag_db_iffcodeinfo _item;
        _item.iffcode = src;
        _item.fusion_id = iffcodeinfo.fusion_id;

        QString iff_agentss;

        for(auto itor = iffcodeinfo.iff_agents.begin(); itor != iffcodeinfo.iff_agents.end(); itor++)
        {
            iff_agentss += QString("id:%1 \n").arg(itor->first);
        }
        _item.iff_agentss = iff_agentss.toStdString();
        DataBaseSaveManager::getInstance().save_iffcodeinfo_to_db(std::move(_item));
    }
}

void GaeactorProcessMonitor::update_frametext_slot(const QString &agentIdSnd, const QString &agentIdRcv, const QString &cmmstkUsage, const QString &engineKeyedName, const QString &frameHexTxt, const QString &frameHexTxtori)
{
    tag_db_frametext _item;
    _item.agentIdSnd = agentIdSnd.toULongLong();
    _item.agentIdRcv = agentIdRcv.toULongLong();
    _item.cmmstkUsage = cmmstkUsage.toStdString();
    _item.engineKeyedName = engineKeyedName.toStdString();
    _item.frameHexTxt = frameHexTxt.toStdString();
    _item.frameHexTxtori = frameHexTxtori.toStdString();

    DataBaseSaveManager::getInstance().save_frametext_to_db(std::move(_item));
}

void GaeactorProcessMonitor::update_debug_slot_ex(msg::DebugInfo::msg_Debug_Info_Array *pdata)
{
    uint64_t packindex = pdata->packindex();
    dispatch_data(pdata);
#if 1

    for(int k = 0; k < pdata->debug_info_size(); k++)
    {
        ::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info = pdata->mutable_debug_info(k);

        if(pmsg_Debug_Info)
        {
            const msg::DebugInfo::msg_Debug_Info &pData = *pmsg_Debug_Info;

            INT32 messagecode=pData.messagecode();
            UINT64 agentid = pData.agentid();

            UINT64 timestamp = pData.timestamp();
            QString doeconfigsig = QString::fromStdString(pData.doeconfigsig());
            QString doeinstsignature = QString::fromStdString(pData.doeinstsignature());
            double sim_time = pData.sim_time();


            switch (messagecode)
            {
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
            {
                if(/*(m_pHDF5SaveHandle && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_USERDEF()) ||*/
                    runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    uint64_t info_index = pData.elements_array().infoindex();
                    for(int j = 0; j < pData.elements_array().elements_size(); j++)
                    {
                        const ::msg::DebugInfo::msg_Debug_Element &pmsg_Debug_Element = pData.elements_array().elements(j);
                        ::msg::DebugInfo::E_DEBUG_DATATYPE datatype = pmsg_Debug_Element.datatype();

                        tagUserdefItem _tagOODAItem;
                        _tagOODAItem.infoindex = info_index;
                        _tagOODAItem.agentid = pData.agentid();
                        _tagOODAItem.timestamp =  pData.timestamp();
                        _tagOODAItem.sim_time= pData.sim_time();
                        std::string dataname = pmsg_Debug_Element.dataname();
                        _tagOODAItem.varname = dataname;
                        switch(datatype)
                        {
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_INTEGER:
                        {
                            _tagOODAItem.content_integer = pmsg_Debug_Element.int_value();
                            _tagOODAItem.data_type = "integer";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
                        {
                            _tagOODAItem.content_number = pmsg_Debug_Element.double_value();
                            _tagOODAItem.data_type = "number";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
                        {
                            _tagOODAItem.content_string = pmsg_Debug_Element.string_value();
                            _tagOODAItem.data_type = "string";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
                        {
                            _tagOODAItem.content_string = pmsg_Debug_Element.string_value();
                            _tagOODAItem.data_type = "bytes";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRINGS:
                        {
                            QString strlist;
                            for(int k = 0; k < pmsg_Debug_Element.stringlist_value().list_value_size(); k++)
                            {
                                strlist+=  QString("%1 ").arg(QString::fromStdString(pmsg_Debug_Element.stringlist_value().list_value(k)));
                            }
                            _tagOODAItem.content_string = strlist.toStdString();
                            _tagOODAItem.data_type = "strings";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_POSITION:
                        {
                            QString strlist;
                            strlist=  QString("x:%1 y:%2 z:%3 simtime:%4 ").arg(QString::number(pmsg_Debug_Element.position_val().x()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().y()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().z()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().sim_time()));

                            _tagOODAItem.content_position_x = pmsg_Debug_Element.position_val().x();
                            _tagOODAItem.content_position_y = pmsg_Debug_Element.position_val().y();
                            _tagOODAItem.content_position_z = pmsg_Debug_Element.position_val().z();
                            _tagOODAItem.content_sim_timestamp = pmsg_Debug_Element.position_val().sim_time();
                            _tagOODAItem.data_type = "position";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_LOCATION:
                        {
                            QString strlist;
                            strlist=  QString("lon:%1 lat:%2 hgt:%3 ref:%4 simtime:%5 ").arg(QString::number(pmsg_Debug_Element.location_val().lon()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().lat()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().hgt()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().ref()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().sim_time()));
                            _tagOODAItem.content_location_lon = pmsg_Debug_Element.location_val().lon();
                            _tagOODAItem.content_location_lat = pmsg_Debug_Element.location_val().lat();
                            _tagOODAItem.content_location_hgt = pmsg_Debug_Element.location_val().hgt();
                            _tagOODAItem.content_location_ref = pmsg_Debug_Element.location_val().ref();
                            _tagOODAItem.content_sim_timestamp = pmsg_Debug_Element.location_val().sim_time();
                            _tagOODAItem.data_type = "position";
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_WAYPOINTS:
                        {
                            //                    contentstr += QString("%1 : %2  ").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                        }
                        break;
                        default:break;
                        }
                        if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                        {
                            DataBaseSaveManager::getInstance().save_userdef_to_db(std::move(_tagOODAItem));
                        }
                    }
                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
            {
                if(/*(m_pHDF5SaveHandle && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_INERVALVAR()) ||*/
                    runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    std::unordered_map<std::string, double> dvals;
                    std::unordered_map<std::string, std::string> svals;
                    uint64_t info_index = pData.elements_array().infoindex();
                    for(int j = 0; j < pData.elements_array().elements_size(); j++)
                    {
                        const ::msg::DebugInfo::msg_Debug_Element &pmsg_Debug_Element = pData.elements_array().elements(j);
                        ::msg::DebugInfo::E_DEBUG_DATATYPE datatype = pmsg_Debug_Element.datatype();

                        std::string dataname = pmsg_Debug_Element.dataname();
                        switch(datatype)
                        {
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_INTEGER:
                        {
                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.int_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
                        {
                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.double_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
                        {
                            svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
                        {
                            svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRINGS:
                        {
                            QString strlist;
                            for(int k = 0; k < pmsg_Debug_Element.stringlist_value().list_value_size(); k++)
                            {
                                strlist+=  QString("%1 ").arg(QString::fromStdString(pmsg_Debug_Element.stringlist_value().list_value(k)));
                            }
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_POSITION:
                        {
                            QString strlist;
                            strlist=  QString("x:%1 y:%2 z:%3 simtime:%4 ").arg(QString::number(pmsg_Debug_Element.position_val().x()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().y()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().z()))
                                          .arg(QString::number(pmsg_Debug_Element.position_val().sim_time()));
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_LOCATION:
                        {
                            QString strlist;
                            strlist=  QString("lon:%1 lat:%2 hgt:%3 ref:%4 simtime:%5 ").arg(QString::number(pmsg_Debug_Element.location_val().lon()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().lat()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().hgt()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().ref()))
                                          .arg(QString::number(pmsg_Debug_Element.location_val().sim_time()));
                            svals.insert(std::make_pair(dataname, strlist.toStdString()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_WAYPOINTS:
                        {
                            //                    contentstr += QString("%1 : %2  ").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                        }
                        break;
                        default:break;
                        }
                    }


                    tagIntervalVar _tagIntervalVar;

                    memset(&_tagIntervalVar,0, sizeof(_tagIntervalVar));

                    _tagIntervalVar.infoindex = info_index;
                    _tagIntervalVar.messagecode = pData.messagecode();
                    _tagIntervalVar.agentid = pData.agentid();
                    _tagIntervalVar.timestamp =  pData.timestamp();
                    memcpy_s(_tagIntervalVar.doeconfigsig, sizeof(_tagIntervalVar.doeconfigsig), pData.doeconfigsig().c_str(), pData.doeconfigsig().size());
                    memcpy_s(_tagIntervalVar.doeinstsignature, sizeof(_tagIntervalVar.doeinstsignature), pData.doeinstsignature().c_str(), pData.doeinstsignature().size());
                    _tagIntervalVar.sim_time= pData.sim_time();

                    _tagIntervalVar.fbb_alon=dvals.at("fbb_alon");
                    _tagIntervalVar.fbb_alat=dvals.at("fbb_alat");
                    _tagIntervalVar.fbb_ahgt=dvals.at("fbb_ahgt");
                    _tagIntervalVar.fbb_abdist=dvals.at("fbb_abdist");
                    _tagIntervalVar.fbb_aref=QString::fromStdString(svals.at("fbb_aref")).toInt();
                    _tagIntervalVar.fbb_asimtime=dvals.at("fbb_asimtime");
                    _tagIntervalVar.fbb_aid=QString::fromStdString(svals.at("fbb_aid")).toULongLong();
                    _tagIntervalVar.fbb_usage= (UINT8)QString::fromStdString(svals.at("fbb_usage")).toUInt();
                    _tagIntervalVar.fbb_modsig= QString::fromStdString(svals.at("fbb_modsig")).toULongLong();
                    _tagIntervalVar.fbb_field=QString::fromStdString(svals.at("fbb_field")).toInt();

                    _tagIntervalVar.fbb_poi_key=QString::fromStdString(svals.at("fbb_poi_key")).toULongLong();
                    _tagIntervalVar.fbb_bid=QString::fromStdString(svals.at("fbb_bid")).toULongLong();

                    _tagIntervalVar.fbb_blon=dvals.at("fbb_blon");
                    _tagIntervalVar.fbb_blat=dvals.at("fbb_blat");
                    _tagIntervalVar.fbb_bhgt=dvals.at("fbb_bhgt");
                    _tagIntervalVar.fbb_bref=QString::fromStdString(svals.at("fbb_bref")).toInt();
                    _tagIntervalVar.fbb_bsimtime=dvals.at("fbb_bsimtime");

                    _tagIntervalVar.fbb_event_type=dvals.at("fbb_event_type");
                    _tagIntervalVar.fbb_event_timestamp=dvals.at("fbb_event_timestamp");

                    _tagIntervalVar.fbb_a_sensingid=QString::fromStdString(svals.at("fbb_a_sensingid")).toULongLong(),

                    _tagIntervalVar.fbb_self_id=QString::fromStdString(svals.at("fbb_self_id")).toULongLong();


                    memcpy_s(_tagIntervalVar.fbb_self_iffcode, sizeof(_tagIntervalVar.fbb_self_iffcode), svals.at("fbb_self_iffcode").c_str(), svals.at("fbb_self_iffcode").size());
                    memcpy_s(_tagIntervalVar.fbb_a_iffcode, sizeof(_tagIntervalVar.fbb_a_iffcode), svals.at("fbb_a_iffcode").c_str(), svals.at("fbb_a_iffcode").size());
                    memcpy_s(_tagIntervalVar.fbb_b_iffcode, sizeof(_tagIntervalVar.fbb_b_iffcode), svals.at("fbb_b_iffcode").c_str(), svals.at("fbb_b_iffcode").size());

                    _tagIntervalVar.fbb_sensorulidType=dvals.at("fbb_sensorulidType");
                    _tagIntervalVar.fbb_entityulidType= dvals.at("fbb_entityulidType");
                    if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                    {
                        DataBaseSaveManager::getInstance().save_intervalvar_to_db(_tagIntervalVar);
                    }

                    if(m_pHDF5SaveHandle && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_INERVALVAR())
                    {
                        m_pHDF5SaveHandle->update_intervalvar_slot(agentid, _tagIntervalVar);
                    }
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS:
            {
                QString strismissionable;
                uint64_t info_index = pData.agent_pos().infoindex();
                switch(pData.agent_pos().ismissionable())
                {
                case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE:strismissionable = "enable";break;
                case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE:strismissionable = "disable";break;
                default:strismissionable = "unkown";break;
                }

                QString strisnavigating;
                switch(pData.agent_pos().isnavigating())
                {
                case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_ENABLE:strisnavigating = "enable";break;
                case ::msg::DebugInfo::E_DEBUG_STATUS_TYPE_DISABLE:strisnavigating = "disable";break;
                default:strisnavigating = "unkown";break;
                }

                QString working_lifespan_status;
                switch(pData.agent_pos().working_lifespan_status())
                {
                case 1:working_lifespan_status = "AgentLifeSpanWorking";break;
                case 2:working_lifespan_status = "AgentLifeSpanExited";break;
                case 3:working_lifespan_status = "AgentLifeSpanInValid";break;
                default:working_lifespan_status = "unkown";break;
                }

                QString clear_lifespan_status;
                switch(pData.agent_pos().clear_lifespan_status())
                {
                case 0:clear_lifespan_status = "E_LIFESPAN_STATUS_VALID";break;
                case 1:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID_STOP_STEP";break;
                case 2:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES";break;
                case 3:clear_lifespan_status = "E_LIFESPAN_STATUS_INVALID";break;
                default:clear_lifespan_status = "unkown";break;
                }

                tagAgentPos _tagAgentPos;

                memset(&_tagAgentPos,0, sizeof(_tagAgentPos));

                _tagAgentPos.infoindex = info_index;
                _tagAgentPos.messagecode=pData.messagecode();
                _tagAgentPos. agentid=pData.agentid();
                _tagAgentPos. timestamp=pData.timestamp();
                memcpy_s(_tagAgentPos.doeconfigsig, sizeof(_tagAgentPos.doeconfigsig), pData.doeconfigsig().c_str(), pData.doeconfigsig().size());
                memcpy_s(_tagAgentPos.doeinstsignature, sizeof(_tagAgentPos.doeinstsignature), pData.doeinstsignature().c_str(), pData.doeinstsignature().size());
                memcpy_s(_tagAgentPos.agentkeyword, sizeof(_tagAgentPos.agentkeyword), pData.agent_pos().agentkeyword().c_str(), pData.agent_pos().agentkeyword().size());
                _tagAgentPos.sim_time = pData.sim_time();
                _tagAgentPos.time_step = pData.agent_pos().time_step();
                _tagAgentPos.path_length = pData.agent_pos().path_length();
                _tagAgentPos.longitude = pData.agent_pos().longitude();
                _tagAgentPos.latitude = pData.agent_pos().latitude();
                _tagAgentPos.amsl = pData.agent_pos().amsl();
                _tagAgentPos.ref = pData.agent_pos().ref();
                _tagAgentPos.roll = pData.agent_pos().roll();
                _tagAgentPos.pitch = pData.agent_pos().pitch();
                _tagAgentPos.yaw = pData.agent_pos().yaw();
                _tagAgentPos.speed = pData.agent_pos().speed();

                _tagAgentPos.missionable = (INT32)pData.agent_pos().ismissionable();
                _tagAgentPos.isnavigating = (INT32)pData.agent_pos().isnavigating();
                _tagAgentPos.working_AgentLifeSpanstatus = (INT32)pData.agent_pos().working_lifespan_status();
                _tagAgentPos.clear_AgentLifeSpanstatus = (INT32)pData.agent_pos().clear_lifespan_status();
                _tagAgentPos.parentagentid = pData.agent_pos().parent();
                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA()
                    && should_record_snapshot("agentpos:" + std::to_string(_tagAgentPos.agentid)))
                {
                    DataBaseSaveManager::getInstance().save_agentpos_to_db(_tagAgentPos);
                }

                if(m_pHDF5SaveHandle && runningmode::RunningModeConfig::getInstance().get_USING_RECORD_HDF5_DATA_AGENTPOS())
                {
                    m_pHDF5SaveHandle->update_agentpos_slot(agentid, _tagAgentPos);
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_SENSOR:
            {
            }
            break;

            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_OODA:
            {
                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    uint64_t info_index = pData.ooda_info().infoindex();

                    QString src = QString::fromStdString(pData.ooda_info().src());
                    QString dst = QString::fromStdString(pData.ooda_info().dst());

                    UINT64 src_agentid = 0;
                    UINT64 dst_agentid = 0;
                    if(!src.isEmpty())
                    {
                        if(src.startsWith("tgtfsn_id_"))
                        {
                            auto srclist = src.split("_");
                            src_agentid = srclist.at(2).toULongLong();
                        }
                        else
                        {
                            src_agentid = src.toULongLong();
                        }
                    }

                    if(!dst.isEmpty())
                    {
                        if(dst.startsWith("tgtfsn_id_"))
                        {
                            auto dstlist = dst.split("_");
                            dst_agentid = dstlist.at(2).toULongLong();
                        }
                        else
                        {
                            dst_agentid = dst.toULongLong();
                        }
                    }
                    tagOODAItem _tagOODAItem{0,
                                             info_index,
                                             pData.ooda_info().src(),
                                             pData.ooda_info().dst(),
                                             src_agentid,
                                             dst_agentid,
                                             pData.ooda_info().oodatype(),
                                             pData.ooda_info().ooda_simtimestamp(),
                                             pData.ooda_info().src_lon(),
                                             pData.ooda_info().src_lat(),
                                             pData.ooda_info().src_hgt(),
                                             pData.ooda_info().src_ref(),
                                             pData.ooda_info().src_sim_timestamp(),
                                             pData.ooda_info().dst_lon(),
                                             pData.ooda_info().dst_lat(),
                                             pData.ooda_info().dst_hgt(),
                                             pData.ooda_info().dst_ref(),
                                             pData.ooda_info().dst_sim_timestamp()};

                    DataBaseSaveManager::getInstance().save_ooda_to_db(std::move(_tagOODAItem));
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_ACTION:
            {
                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    tagActionItem _tagActionItem;
                    uint64_t info_index = pData.action_exec().infoindex();
                    _tagActionItem.infoindex = info_index;
                    _tagActionItem.agentid = pData.agentid();
                    _tagActionItem.timestamp =  pData.timestamp();
                    _tagActionItem.sim_time= pData.sim_time();
                    _tagActionItem.actived = pData.action_exec().actived() == 1 ? true : false;
                    _tagActionItem.axnRunningPlan = pData.action_exec().axnrunningplan();
                    _tagActionItem.actionkeyword = pData.action_exec().actionkeyword();
                    _tagActionItem.actioncalltype = "trigger";
                    _tagActionItem.actioncontent = pData.action_exec().actioncontent();
                    if(_tagActionItem.actived)
                    {
                        if(fabs(_tagActionItem.axnRunningPlan) > 1)
                        {
                            if(_tagActionItem.axnRunningPlan > 1)
                            {
                                _tagActionItem.actioncalltype = "period";
                            }
                            else
                            {
                                _tagActionItem.actioncalltype = "onece";
                            }
                        }
                    }
                    _tagActionItem.childagentid =0;
                    _tagActionItem.parentagentid =0;
                    _tagActionItem.attachstatus =false;
                    DataBaseSaveManager::getInstance().save_action_exec_to_db(std::move(_tagActionItem));
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_ATTACH_STATUS:
            {
                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    tagActionItem _tagActionItem;
                    uint64_t info_index = pData.agent_attach_status().infoindex();
                    _tagActionItem.infoindex = info_index;
                    _tagActionItem.agentid = pData.agentid();
                    _tagActionItem.timestamp =  pData.timestamp();
                    _tagActionItem.sim_time= pData.sim_time();
                    _tagActionItem.actived = false;
                    _tagActionItem.axnRunningPlan = 0;
                    _tagActionItem.actionkeyword = "";

                    _tagActionItem.attachstatus = pData.agent_attach_status().attachstatus() == 1 ? true : false;
                    _tagActionItem.actioncalltype = pData.agent_attach_status().attachstatus() == 1 ? "attached":"detached";
                    _tagActionItem.childagentid = pData.agent_attach_status().childagentid();
                    _tagActionItem.parentagentid = pData.agent_attach_status().parentagentid();
                    DataBaseSaveManager::getInstance().save_action_exec_to_db(std::move(_tagActionItem));
                }
            }
            break;

            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_INFO:
            {
                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
                {
                    tagAgentInfoItem _tagAgentInfoItem;
                    uint64_t info_index = pData.agent_info().infoindex();
                    _tagAgentInfoItem.infoindex = info_index;
                    _tagAgentInfoItem.agentid = pData.agentid();
                    _tagAgentInfoItem.timestamp =  pData.timestamp();
                    _tagAgentInfoItem.sim_time= pData.sim_time();

                    _tagAgentInfoItem.agentname = pData.agent_info().agentname();
                    _tagAgentInfoItem.agentkey = pData.agent_info().agentkey();
                    _tagAgentInfoItem.agentiffcode = pData.agent_info().agentiffcode();
                    _tagAgentInfoItem.agentlabel = pData.agent_info().agentlabel();
                    _tagAgentInfoItem.agentclusterCodes = pData.agent_info().agentclustercodes();
                    _tagAgentInfoItem.agentasmParentPath = pData.agent_info().agentasmparentpath();

                    DataBaseSaveManager::getInstance().save_agent_info_to_db(std::move(_tagAgentInfoItem));
                }
            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_SENSORPARAMS:
            {
//                if(runningmode::RunningModeConfig::getInstance().get_USING_RECORD_SQLITE_DATA())
//                {
//                    uint64_t info_index = pData.elements_array().infoindex();
//                    for(int j = 0; j < pData.elements_array().elements_size(); j++)
//                    {
//                        const ::msg::DebugInfo::msg_Debug_Element &pmsg_Debug_Element = pData.elements_array().elements(j);
//                        ::msg::DebugInfo::E_DEBUG_DATATYPE datatype = pmsg_Debug_Element.datatype();

//                        tagUserdefItem _tagOODAItem;
//                        _tagOODAItem.infoindex = info_index;
//                        _tagOODAItem.agentid = pData.agentid();
//                        _tagOODAItem.timestamp =  pData.timestamp();
//                        _tagOODAItem.sim_time= pData.sim_time();
//                        std::string dataname = pmsg_Debug_Element.dataname();
//                        _tagOODAItem.varname = dataname;
//                        switch(datatype)
//                        {
//                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_INTEGER:
//                        {
//                            _tagOODAItem.content_integer = pmsg_Debug_Element.int_value();
//                            _tagOODAItem.data_type = "integer";
//                        }
//                        break;
//                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
//                        {
//                            _tagOODAItem.content_number = pmsg_Debug_Element.double_value();
//                            _tagOODAItem.data_type = "number";
//                        }
//                        break;
//                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
//                        {
//                            _tagOODAItem.content_string = pmsg_Debug_Element.string_value();
//                            _tagOODAItem.data_type = "string";
//                        }
//                        break;
//                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
//                        {
//                            _tagOODAItem.content_string = pmsg_Debug_Element.string_value();
//                            _tagOODAItem.data_type = "bytes";
//                        }
//                        break;
//                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRINGS:
//                        {
//                            QString strlist;
//                            for(int k = 0; k < pmsg_Debug_Element.stringlist_value().list_value_size(); k++)
//                            {
//                                strlist+=  QString("%1 ").arg(QString::fromStdString(pmsg_Debug_Element.stringlist_value().list_value(k)));
//                            }
//                            _tagOODAItem.content_string = strlist.toStdString();
//                            _tagOODAItem.data_type = "strings";
//                        }
//                        break;
//                        default:break;
//                        }
//                        DataBaseSaveManager::getInstance().save_sensorparams_to_db(std::move(_tagOODAItem));
//                    }
//                    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                }
            }
            break;
            default:
                break;
            }
        }
    }
#endif
}

void GaeactorProcessMonitor::dispatch_data(const msg::DebugInfo::msg_Debug_Info_Array *data)
{
#if 0
    uint32_t len = data->ByteSizeLong();
    static UINT64 datasize = 0;
    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static UINT64 lasttimestampmapms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 intervalms = fabs(currentTimeStamp - lasttimestampmapms);
    datasize += len;
    static double KB_s = 0.0;
    static double MB_s = 0.0;
    static double GB_s = 0.0;
    if(intervalms > 1000)
    {
        lasttimestampmapms = currentTimeStamp;
        KB_s = datasize/1024;
        MB_s = KB_s/1024;
        GB_s = MB_s/1024;
        datasize = 0;
    }
    static uint64_t recvpackindex = 0;
    std::cout <<data->packindex()<<" "<<recvpackindex<<" "<<(data->packindex() - recvpackindex)<< " received total len: " <<datasize<<" cur len "<< len <<"  "<<KB_s<<" KB/S "<<MB_s<< " MB/S "<<GB_s<< " GB/S\n";
    recvpackindex++;
    QByteArray by;
    by.resize(len);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    BYTE * pdata = (BYTE *)(by.data());
    data->SerializeToArray(pdata, len);
    gaeactorcomm::SocketAddr addr("127.0.0.1",55555);
    mudp.sendto(addr, (const char *)pdata, len);
#endif
}

void GaeactorProcessMonitor::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto infotype = jsonobj.value("infotype").toString();
    auto status = jsonobj.value("status").toString();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
        //        std::cout<<"deal gaeactorhub_agent_changed reset"<< std::endl;
        if((infotype == "agent_update") && (status == "reset"))
        {
            if(jsonobj.contains("base_log_dir") && jsonobj.value("base_log_dir").isString())
            {
                auto base_log_dir = jsonobj.value("base_log_dir").toString();
                if(!base_log_dir.isEmpty())
                {
                    std::stringstream ss;
                    ss<<SettingsConfig::getInstance().getCommserviceName()<<" reset update base_log_dir "<<base_log_dir.toStdString()<<"\n";
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str();
                    SettingsConfig::getInstance().set_base_log_dir(base_log_dir);
                    QMetaObject::invokeMethod(this, "initialize_hdf5_save_handle", Qt::QueuedConnection);
                }
            }
            m_bRunningFinished = false;
//            reset();
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR))
    {
        if(infotype == "gaeactorhub_update_entering")
        {
        }
        else if(infotype == "gaeactorhub_update_exiting")
        {
            if(!m_bRunningFinished)
            {
                if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_DEBUG_INFO())
                {
                    double anti_interference_comm = jsonobj.value("anti_interference_comm").toDouble();
                    double _dectecprecision = jsonobj.value("dectecprecision").toDouble();
                    double _resolutionratio = jsonobj.value("resolutionratio").toDouble();
                    m_bRunningFinished = true;
                    std::stringstream ss;
                    ss<<"receive gaeactorhub_update_exiting trigger to  register_taskflow_schedule to deal \n";
                    TRACE_LOG_PRINT_EX2(ss);
                    std::cout<<ss.str();
                    TaskFlowManager::getInstance().set_anti_interference_comm(anti_interference_comm);
                    TaskFlowManager::getInstance().setResolutionratio(_resolutionratio);
                    TaskFlowManager::getInstance().setDectecprecision(_dectecprecision);
                    TaskFlowManager::getInstance().register_taskflow_schedule(E_EVENT_TYPE_ID_TRIGGER_TASKFLOW_RUN_RESULT);
                }
                else
                {
                    QJsonObject jsonobj;
                    jsonobj.insert("status","finished");
                    jsonobj.insert("resultfilepath",QString::fromStdString(""));
                    jsonobj.insert("content",QJsonObject());
                    geactorprocessmonitor::GaeactorProcessMonitor::getInstance().send_custom_cmd_process_by_ecal("deal_evaluate_taskflow_finished","gaeactorhub", aos::AosKernelCommon::json_object_to_string(jsonobj));
                }
            }
        }
    }
}

void GaeactorProcessMonitor::setRunningFinished(bool newRunningFinished)
{
    m_bRunningFinished = newRunningFinished;
}

}
