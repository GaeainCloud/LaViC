#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "runningmodeconfig.h"
#include <QHeaderView>
#include <QStandardItemModel>
#include <QStringList>
#include <QTableView>
#include "settingsconfig.h"

#include "./proto/protoc/ProcessTransInfo.pb.h"
#include "./proto/protoc/DebugInfo.pb.h"
#include <QDir>


#ifdef Q_OS_WIN32
#elif defined(Q_OS_LINUX)
int memcpy_s(void *det, size_t detSize, const void * src, size_t srcSize)
{
    uint8_t errorcode = 0;
    if (srcSize > detSize || src == NULL || det == NULL)
    {
        if (srcSize > detSize)
        {
            memcpy(det, src, detSize-1);
        }
        else if (src == NULL || det == NULL)
        {
            errorcode = 2;
        }
        return -1;
    }
    else
    {
        memcpy(det, src, srcSize);
    }
    return 1;
}
#endif

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_show_debug_agentid(0)
    , m_cur_select_tableview(nullptr)
{

    qRegisterMetaType<gaeacomm::SensingConnection>("gaeacomm::SensingConnection");
    qRegisterMetaType<gaeacomm::TargetInformationBase_ex>("gaeacomm::TargetInformationBase_ex");
    qRegisterMetaType<gaeacomm::EdgeInformation>("gaeacomm::EdgeInformation");
    qRegisterMetaType<TARGETHANDING_KEY>("TARGETHANDING_KEY");
    qRegisterMetaType<UINT64>("UINT64");
    qRegisterMetaType<INT32>("INT32");
    qRegisterMetaType<std::string>("std::string");
    qRegisterMetaType<QHash<QString, QString>>("QHash<QString, QString>");
    qRegisterMetaType<::msg::DebugInfo::msg_Debug_Info_Array>("::msg::DebugInfo::msg_Debug_Info_Array");



    ui->setupUi(this);

    m_pQtTreePropertyBrowser = new QtTreePropertyBrowser(this);

    ui->horizontalLayout_4->addWidget(m_pQtTreePropertyBrowser);
    m_pVarManager = new QtVariantPropertyManager();

    m_debug_groupitem1  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("vardefs"));//添加组
    m_debug_groupitem2  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("ooda vardefs"));//添加组
    m_debug_groupitem3  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("agentpos"));//添加组



    m_tabWidget = new QTabWidget(this);
    m_tabWidget->setObjectName(QString::fromUtf8("tabWidget"));

    sensingconnections_display();
    edgeinfomation_display();
    targetinfomation_display();
    targethandinginfomation_display();
    agents_display();
    simparams_display();
    iffcode_display();
    frametext_display();
    m_tabWidget->setCurrentIndex(0);
    init();

    ui->horizontalLayout_3->addWidget(m_tabWidget);


    currentChanged_slot(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::init()
{

    connect(this,&MainWindow::update_sensingconnections_sig,this,&MainWindow::update_sensingconnections_slot);
    connect(this,&MainWindow::update_targetinfomation_sig,this,&MainWindow::update_targetinfomation_slot);
    connect(this,&MainWindow::update_edgeinfomation_sig,this,&MainWindow::update_edgeinfomation_slot);
    connect(this,&MainWindow::update_targethanding_sig,this,&MainWindow::update_targethanding_slot);
    connect(this,&MainWindow::update_agent_sig,this,&MainWindow::update_agent_slot);
    connect(this,&MainWindow::update_simparams_sig,this,&MainWindow::update_simparams_slot);
    connect(this,&MainWindow::update_iffcode_sig,this,&MainWindow::update_iffcode_slot);
    connect(this,&MainWindow::update_frametext_sig,this,&MainWindow::update_frametext_slot);
    connect(this,&MainWindow::update_debug_sig,this,&MainWindow::update_debug_slot);
    connect(this,&MainWindow::update_debug_sig_ex,this,&MainWindow::update_debug_slot_ex);


    connect(m_tabWidget,&QTabWidget::currentChanged,this,&MainWindow::currentChanged_slot);


    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {


#ifdef USING_PROTO_ARRAY

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SensingConnection_array>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
                                                                                                                                     std::bind(&MainWindow::subscribe_updateSensingGraph_Array_callback,
                                                                                                                                               this,
                                                                                                                                               std::placeholders::_1,
                                                                                                                                               std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetInformationBase_array>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
                                                                                                                                         std::bind(&MainWindow::subscribe_updateTargetInfoList_Array_callback,
                                                                                                                                                   this,
                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                   std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_updateEdgeInfoList_Array_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str(),
                                                                                                                                                    std::bind(&MainWindow::subscribe_TargetHandingInformation_content_Array_callback,
                                                                                                                                                              this,
                                                                                                                                                              std::placeholders::_1,
                                                                                                                                                              std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str(),
                                                                                                                                                         std::bind(&MainWindow::subscribe_TargetHandingInformation_threatstatus_Array_callback,
                                                                                                                                                                   this,
                                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                                   std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str(),
                                                                                                                                                       std::bind(&MainWindow::subscribe_TargetHandingInformation_agentdetect_Array_callback,
                                                                                                                                                                 this,
                                                                                                                                                                 std::placeholders::_1,
                                                                                                                                                                 std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                                                                        std::bind(&MainWindow::subscribe_TargetHandingInformation_followagent_Array_callback,
                                                                                                                                                                  this,
                                                                                                                                                                  std::placeholders::_1,
                                                                                                                                                                  std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str(),
                                                                                                                                                            std::bind(&MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback,
                                                                                                                                                                      this,
                                                                                                                                                                      std::placeholders::_1,
                                                                                                                                                                      std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation_array>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_updateEdgeInfoList_Array_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentInfo_array>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_Agent_content_Array_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentLocation_array>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str(),
                                                                                                                                       std::bind(&MainWindow::subscribe_Agent_location_Array_callback,
                                                                                                                                                 this,
                                                                                                                                                 std::placeholders::_1,
                                                                                                                                                 std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SimParams>(E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_SIMPARAMS_STR).c_str(),
                                                                                                                             std::bind(&MainWindow::subscribe_Simparams_callback,
                                                                                                                                       this,
                                                                                                                                       std::placeholders::_1,
                                                                                                                                       std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_Iffcode>(E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_IFFCODE_STR).c_str(),
                                                                                                                           std::bind(&MainWindow::subscribe_Iffcode_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));

#else
        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SensingConnection>(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATESENSINGGRAPH_STR).c_str(),
                                                                                                                                     std::bind(&MainWindow::subscribe_updateSensingGraph_callback,
                                                                                                                                               this,
                                                                                                                                               std::placeholders::_1,
                                                                                                                                               std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetInformationBase>(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETINFO_STR).c_str(),
                                                                                                                                         std::bind(&MainWindow::subscribe_updateTargetInfoList_callback,
                                                                                                                                                   this,
                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                   std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_updateEdgeInfoList_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_content>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_CONTENT_STR).c_str(),
                                                                                                                                                    std::bind(&MainWindow::subscribe_TargetHandingInformation_content_callback,
                                                                                                                                                              this,
                                                                                                                                                              std::placeholders::_1,
                                                                                                                                                              std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_THREATSTATUS_STR).c_str(),
                                                                                                                                                         std::bind(&MainWindow::subscribe_TargetHandingInformation_threatstatus_callback,
                                                                                                                                                                   this,
                                                                                                                                                                   std::placeholders::_1,
                                                                                                                                                                   std::placeholders::_2));



        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_AGENTDECT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_AGENTDECT_STR).c_str(),
                                                                                                                                                       std::bind(&MainWindow::subscribe_TargetHandingInformation_agentdetect_callback,
                                                                                                                                                                 this,
                                                                                                                                                                 std::placeholders::_1,
                                                                                                                                                                 std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_FOLLOWAGENT_STR).c_str(),
                                                                                                                                                        std::bind(&MainWindow::subscribe_TargetHandingInformation_followagent_callback,
                                                                                                                                                                  this,
                                                                                                                                                                  std::placeholders::_1,
                                                                                                                                                                  std::placeholders::_2));




        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin>(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE,SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATETARGETHANDING_COGNITIVEPLUGIN_STR).c_str(),
                                                                                                                                                            std::bind(&MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_callback,
                                                                                                                                                                      this,
                                                                                                                                                                      std::placeholders::_1,
                                                                                                                                                                      std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_EdgeInformation>(E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEEDGE_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_updateEdgeInfoList_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentInfo>(E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_CONTENT_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_Agent_content_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_AgentLocation>(E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATEAGENT_LOCATION_STR).c_str(),
                                                                                                                                   std::bind(&MainWindow::subscribe_Agent_location_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));


        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_SimParams>(E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_SIMPARAMS_STR).c_str(),
                                                                                                                             std::bind(&MainWindow::subscribe_Simparams_callback,
                                                                                                                                       this,
                                                                                                                                       std::placeholders::_1,
                                                                                                                                       std::placeholders::_2));

        gaeacomm::GaeaComm::getInstance().conn_channel().appendProtoSubscribeChannel<::msg::ProcessTransInfo::msg_Iffcode>(E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE, SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_UPDATE_IFFCODE_STR).c_str(),
                                                                                                                                 std::bind(&MainWindow::subscribe_Iffcode_callback,
                                                                                                                                           this,
                                                                                                                                           std::placeholders::_1,
                                                                                                                                           std::placeholders::_2));
#endif

        m_subscribe_channel_comm_stack_recv_from_commclusterservice = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(SettingsConfig::getInstance().getTopicChannelFormat(COMMCLUSTERSVICE_TO_GAEACTOR_HUB_TOPIC).c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::CommStackFrameElement::msg_CommStackFrameElement_Array>(m_subscribe_channel_comm_stack_recv_from_commclusterservice,
                                                                                                                                      std::bind(&MainWindow::subscribe_frametext_callback,
                                                                                                                                                this,
                                                                                                                                                std::placeholders::_1,
                                                                                                                                                std::placeholders::_2));


        m_subscribe_channel_debug_infos = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::DebugInfo::msg_Debug_Info_Array>(SettingsConfig::getInstance().getTopicChannelFormat("debug_info").c_str());

        gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::DebugInfo::msg_Debug_Info_Array>(m_subscribe_channel_debug_infos,
                                                                                                                     std::bind(&MainWindow::subscribe_debuginfos_callback,
                                                                                                                               this,
                                                                                                                               std::placeholders::_1,
                                                                                                                               std::placeholders::_2));
    }
}





void MainWindow::subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData)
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

void MainWindow::subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData)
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

void MainWindow::subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData)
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

void MainWindow::subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData)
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

void MainWindow::subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData)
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

void MainWindow::subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData)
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

void MainWindow::subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData)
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

void MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData)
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


void MainWindow::subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData)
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

void MainWindow::subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData)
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

void MainWindow::subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData)
{
    //    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateSensingGraph_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_SensingConnection *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection *>(pData);
    if(pmsg && m_tabWidget->currentIndex() == 0)
    {
        gaeacomm::SensingConnection src;
        gaeacomm::GaeaComm::getInstance().conn_channel().SensingConnectionDeSerializeProto(src,pmsg);
        emit update_sensingconnections_sig(src);
    }

}

void MainWindow::subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateTargetInfoList_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_TargetInformationBase *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase *>(pData);

    if(pmsg && m_tabWidget->currentIndex() == 2)
    {
        gaeacomm::TargetInformationBase_ex src;
        gaeacomm::GaeaComm::getInstance().conn_channel().TargetInformationBase_exDeSerializeProto(src,pmsg);
        emit update_targetinfomation_sig(src);


        if(m_tabWidget->currentIndex() == 3)
        {
            TARGETHANDING_KEY _TARGETHANDING_KEY{pData->target_index_(), pData->handling_agnt_ids_hash_key()};
            emit update_targethanding_sig(_TARGETHANDING_KEY);
        }
    }
}

void MainWindow::subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_content_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 3)
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 3)
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 3)
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_followagent_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 3)
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 3)
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        emit update_targethanding_sig(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateEdgeInfoList_callback(channel_info, pData);

    ::msg::ProcessTransInfo::msg_EdgeInformation *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation *>(pData);

    if(pmsg && m_tabWidget->currentIndex() == 1)
    {
        gaeacomm::EdgeInformation src;
        gaeacomm::GaeaComm::getInstance().conn_channel().EdgeInformationDeSerializeProto(src,pmsg);
        emit update_edgeinfomation_sig(src);
    }

}

void MainWindow::subscribe_Agent_content_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentInfo *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_content_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 4)
    {
        emit update_agent_sig(pData->agntid_());
    }
}

void MainWindow::subscribe_Agent_location_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentLocation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_location_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 4)
    {
        emit update_agent_sig(pData->agntid_());
    }
}

void MainWindow::subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Simparams_callback(channel_info, pData);
    if(m_tabWidget->currentIndex() == 5)
    {
        emit update_simparams_sig();
    }
}

void MainWindow::subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Iffcode_callback(channel_info, pData);
//    if(m_tabWidget->currentIndex() == 6)
    {
        emit update_iffcode_sig(pData->iffcode());
    }
}

void MainWindow::subscribe_frametext_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pData)
{
    if(m_tabWidget->currentIndex() == 7)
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

void MainWindow::subscribe_debuginfos_callback(const COMM_CHANNEL_INFO &channel_info, const msg::DebugInfo::msg_Debug_Info_Array *pData)
{
    ::msg::DebugInfo::msg_Debug_Info_Array *pmsg_debug_Array = const_cast<::msg::DebugInfo::msg_Debug_Info_Array *>(pData);
    if(pmsg_debug_Array)
    {

        uint64_t packindex = pmsg_debug_Array->packindex();
#if 0
        emit update_debug_sig_ex(pmsg_debug_Array);
#else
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

                QString contentstr;
                QHash<QString, QString> contentmap;

                switch (messagecode) {
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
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
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                            contentmap.insert(QString::fromStdString(dataname), QString::number(pmsg_Debug_Element.int_value()));
                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.int_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.double_value());
                            contentmap.insert(QString::fromStdString(dataname), QString::number(pmsg_Debug_Element.double_value()));

                            dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.double_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.string_value()));
                            contentmap.insert(QString::fromStdString(dataname), QString::fromStdString(pmsg_Debug_Element.string_value()));
                            svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                        }
                        break;
                        case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
                        {
                            contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.binary_data()));
                            contentmap.insert(QString::fromStdString(dataname), QString::fromStdString(pmsg_Debug_Element.string_value()));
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
                            contentmap.insert(QString::fromStdString(dataname), strlist);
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
                            contentmap.insert(QString::fromStdString(dataname), strlist);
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
                            contentmap.insert(QString::fromStdString(dataname), strlist);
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

                    contentstr += QString("[agentkeyword : %1][ismissionable : %2 ][isnavigating : %3 ][working_lifespan_status : %4 ][clear_lifespan_status : %5 ][parentagentid : %6 ][sim_time : %7 ][time_step : %8 ][path_length : %9 ][lon : %10 ][lat : %11 ][amsl : %12 ][ref : %13 ][roll : %14 ][pitch : %15 ][yaw : %16 ][speed : %17 ]")
                                      .arg(QString::fromStdString(pData.agent_pos().agentkeyword()))
                                      .arg(strismissionable)
                                      .arg(strisnavigating)
                                      .arg(working_lifespan_status)
                                      .arg(clear_lifespan_status)
                                      .arg((pData.agent_pos().parent()))
                                      .arg((pData.sim_time()))
                                      .arg((pData.agent_pos().time_step()))
                                      .arg((pData.agent_pos().path_length()))
                                      .arg((pData.agent_pos().longitude()))
                                      .arg((pData.agent_pos().latitude()))
                                      .arg((pData.agent_pos().amsl()))
                                      .arg((pData.agent_pos().ref()))
                                      .arg((pData.agent_pos().roll()))
                                      .arg((pData.agent_pos().pitch()))
                                      .arg((pData.agent_pos().yaw()))
                                      .arg((pData.agent_pos().speed()));

                    contentmap.insert("agentkeyword", QString::fromStdString(pData.agent_pos().agentkeyword()));
                    contentmap.insert("ismissionable", strismissionable);
                    contentmap.insert("isnavigating", strisnavigating);
                    contentmap.insert("working_lifespan_status", working_lifespan_status);
                    contentmap.insert("clear_lifespan_status", clear_lifespan_status);
                    contentmap.insert("parentagentid", QString::number(pData.agent_pos().parent()));
                    contentmap.insert("sim_time", QString::number(pData.sim_time()));
                    contentmap.insert("time_step", QString::number(pData.agent_pos().time_step()));
                    contentmap.insert("path_length", QString::number(pData.agent_pos().path_length()));
                    contentmap.insert("lon", QString::number(pData.agent_pos().longitude()));
                    contentmap.insert("lat", QString::number(pData.agent_pos().latitude()));
                    contentmap.insert("amsl", QString::number(pData.agent_pos().amsl()));
                    contentmap.insert("ref", QString::number(pData.agent_pos().ref()));
                    contentmap.insert("roll", QString::number(pData.agent_pos().roll()));
                    contentmap.insert("pitch", QString::number(pData.agent_pos().pitch()));
                    contentmap.insert("yaw", QString::number(pData.agent_pos().yaw()));
                    contentmap.insert("speed", QString::number(pData.agent_pos().speed()));
                }
                break;
                case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_SENSOR:
                {
                }
                break;
                default:
                    break;
                }


                if(!contentstr.isEmpty())
                {
                    emit update_debug_sig(messagecode,
                                          agentid,
                                          timestamp,
                                          sim_time,
                                          doeconfigsig,
                                          doeinstsignature,
                                          contentstr,
                                          contentmap);
                }
            }
        };
#if 0
        tbb::parallel_for(tbb::blocked_range<size_t>(0, pmsg_debug_Array->debug_info_size()),
                          [&](const tbb::blocked_range<size_t>& r) {
                              for (size_t index = r.begin(); index != r.end(); ++index)
                              {
                                  ::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info = pmsg_debug_Array->mutable_debug_info(index);
                                  deal(pmsg_Debug_Info);
                              }
                          });
#else
        for(int k = 0; k < pmsg_debug_Array->debug_info_size(); k++)
        {
            ::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info = pmsg_debug_Array->mutable_debug_info(k);
            deal(pmsg_Debug_Info);
        }
#endif
#endif
    }
}

#define TOSTRING(VARNAME) \
item.m_vals.push_back(QString::number(src.VARNAME));

#define STRTOSTRING(VARNAME) \
item.m_vals.push_back(QString::fromStdString(src.VARNAME));


void MainWindow::append_property(QVector<QtVariantProperty *> &_property_dic,
                                 QStringList &headerlabels,
                                 QtVariantProperty *groupItem,
                                 const QString& title)
{
    QtVariantProperty * item = m_pVarManager->addProperty(QVariant::String,title);
    item->setValue("N/A");
    groupItem->addSubProperty(item);
    _property_dic.push_back(item);
    headerlabels<<title;
}

void MainWindow::update_debuginf_property(const UINT64 &agentid, const int &_messagecode)
{
    if(m_show_debug_agentid != agentid)
    {
        m_show_debug_agentid = agentid;
        const std::unordered_map<int, QHash<QString, QString>> &_val = m_debug_infomap.at(agentid);
        QList<QtProperty *> subProperties1 = m_debug_groupitem1->subProperties();
        for(auto it:subProperties1)
        {
            m_debug_groupitem1->removeSubProperty(it);
        }

        QList<QtProperty *> subProperties2 = m_debug_groupitem2->subProperties();
        for(auto it:subProperties2)
        {
            m_debug_groupitem2->removeSubProperty(it);
        }

        QList<QtProperty *> subProperties3 = m_debug_groupitem3->subProperties();
        for(auto it:subProperties3)
        {
            m_debug_groupitem3->removeSubProperty(it);
        }
        QtVariantProperty * _debug_groupitem = nullptr;
        auto itor = _val.begin();
        while(itor != _val.end())
        {
            auto messagecode = itor->first;
            switch (itor->first) {
            case msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
            {
                _debug_groupitem = m_debug_groupitem1;
            }break;
            case msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
            {
                _debug_groupitem = m_debug_groupitem2;
            }break;
            case msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS:
            {
                _debug_groupitem = m_debug_groupitem3;
            }break;
            default:
                break;
            }


            if(_debug_groupitem)
            {
                QList<QtProperty *> subProperties = _debug_groupitem->subProperties();
                for(auto it:subProperties)
                {
                    _debug_groupitem->removeSubProperty(it);
                }

                const QHash<QString, QString>& key_val = itor->second;

                auto _property_dic_itor = m_property_dic.find(messagecode);
                if(_property_dic_itor == m_property_dic.end())
                {
                    m_property_dic.insert(std::make_pair(messagecode, std::unordered_map<QString, QtVariantProperty*>()));
                }
                std::unordered_map<QString, QtVariantProperty*>&message_property = m_property_dic.at(messagecode);
                auto key_val_itor = key_val.begin();
                while(key_val_itor != key_val.end())
                {
                    auto ex_message_property = message_property.find(key_val_itor.key());
                    QtVariantProperty* targetproperty = nullptr;
                    if(ex_message_property != message_property.end())
                    {
                        targetproperty = message_property.at(key_val_itor.key());
                    }
                    else
                    {
                        targetproperty  = m_pVarManager->addProperty(QVariant::String,key_val_itor.key());
                        message_property.insert(std::make_pair(key_val_itor.key(), targetproperty));
                    }
                    targetproperty->setValue(key_val_itor.value());
                    _debug_groupitem->addSubProperty(targetproperty);
                    key_val_itor++;
                }
            }
            itor++;
        }
    }
    else
    {

        QtVariantProperty * _debug_groupitem = nullptr;

        switch (_messagecode) {
        case msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
        {
            _debug_groupitem = m_debug_groupitem1;
        }break;
        case msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
        {
            _debug_groupitem = m_debug_groupitem2;
        }break;
        case msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_POS:
        {
            _debug_groupitem = m_debug_groupitem3;
        }break;
        default:
            break;
        }
        if(_debug_groupitem)
        {
            const std::unordered_map<int, QHash<QString, QString>> &_val = m_debug_infomap.at(agentid);
            const QHash<QString, QString>& key_val = _val.at(_messagecode);
            auto _property_dic_itor = m_property_dic.find(_messagecode);
            if(_property_dic_itor == m_property_dic.end())
            {
                m_property_dic.insert(std::make_pair(_messagecode, std::unordered_map<QString, QtVariantProperty*>()));
            }
            std::unordered_map<QString, QtVariantProperty*>&message_property = m_property_dic.at(_messagecode);

            auto key_val_itor = key_val.begin();
            while(key_val_itor != key_val.end())
            {
                auto ex_message_property = message_property.find(key_val_itor.key());
                if(ex_message_property != message_property.end())
                {
                     QtVariantProperty* targetproperty = message_property.at(key_val_itor.key());
                    targetproperty->setValue(key_val_itor.value());
                }
                else
                {
                     QtVariantProperty* targetproperty = m_pVarManager->addProperty(QVariant::String,key_val_itor.key());
                    targetproperty->setValue(key_val_itor.value());
                     message_property.insert(std::make_pair(key_val_itor.key(), targetproperty));
                    _debug_groupitem->addSubProperty(targetproperty);
                }
                key_val_itor++;
            }
        }
    }
}

void MainWindow::sensingconnections_display()
{
    QStringList headerlabels;
    headerlabels<<"index";
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("sensingconnections"));//添加组

    append_property(m_property_sensingconnections, headerlabels, groupitem, "agnt_aid");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "agnt_bid");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "modsig");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "fldmd_id");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "frq_mnv");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "frq_sdv");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "frq_dst");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "frq_scl");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "frq_usg");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "pwr0_watts");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "ppgt_mdl");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "direction_pitch");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "direction_azimuth");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "emgwpty");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "sndwpty");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "gaingraph");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "sndrcv");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "alon");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "alat");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "ahgt");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "aref");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "asim_timestamp");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "blon");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "blat");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "bhgt");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "bref");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "bsim_timestamp");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "distab");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "timestamp");
    append_property(m_property_sensingconnections, headerlabels, groupitem, "bvalid");
    // 创建数据模型
    m_model_sensinconnections = new MyTableModel(headerlabels.size(),this);


    m_model_sensinconnections->setHeaderLabels(headerlabels);

    // 创建表格视图
    m_tableView_sensingconnections = new QTableView(this);
    m_tableView_sensingconnections->setModel(m_model_sensinconnections);


    // 设置水平表头
    m_tableView_sensingconnections->horizontalHeader()->setVisible(true);  // 显示水平表头
    //        header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    m_tableView_sensingconnections->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_sensingconnections->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_sensingconnections->horizontalHeader()->setSectionsClickable(true); // 可点击排序

    m_tabWidget->addTab(m_tableView_sensingconnections, "sensingconnections");

    m_select_row.insert(std::make_pair(m_tableView_sensingconnections, std::make_tuple(0,groupitem)));


    connect(m_tableView_sensingconnections,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);

}

void MainWindow::targetinfomation_display()
{
    QStringList headerlabels;

    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("targetinfomation"));//添加组


    headerlabels<<"index";
    append_property(m_property_targetinfomation, headerlabels, groupitem, "target_index");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "sensor_modsig_id");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "sensor_route_id");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "sensor_core_id");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "agent_bid");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "rt_target_lon");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "rt_target_lat");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "rt_target_hgt");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "rt_target_ref");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "rt_target_sim_timestamp");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "handling_agnt_ids_hash_key");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "lifespan_ms");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "update_timestamp");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "bvalid");
    append_property(m_property_targetinfomation, headerlabels, groupitem, "iffcode");

    // 创建数据模型
    m_model_targetinfomation = new MyTableModel(headerlabels.size(),this);

    m_model_targetinfomation->setHeaderLabels(headerlabels);
    // 创建表格视图
    m_tableView_targetinfomation = new QTableView(this);
    m_tableView_targetinfomation->setModel(m_model_targetinfomation);


    // 设置水平表头
    m_tableView_targetinfomation->horizontalHeader()->setVisible(true);  // 显示水平表头
    //        header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    m_tableView_targetinfomation->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_targetinfomation->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_targetinfomation->horizontalHeader()->setSectionsClickable(true); // 可点击排序


    m_tabWidget->addTab(m_tableView_targetinfomation, "targets");
    m_select_row.insert(std::make_pair(m_tableView_targetinfomation, std::make_tuple(0,groupitem)));
    connect(m_tableView_targetinfomation,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);

}

void MainWindow::edgeinfomation_display()
{

    QStringList headerlabels;

    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("edgeinfomation"));//添加组

    headerlabels<<"index";

    append_property(m_property_edgeinfomation, headerlabels, groupitem, "n1");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "n2");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "bpositive");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "n1status");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "n2status");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "tmplmodsig");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "modsig_id");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "snr");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "sinr");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "frqusage");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "b_iffcode");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "a_iffcode");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "b_clustercodes");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "a_clustercodes");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "bandwidth");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "transfreqhzbtmp");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "vardefs");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "varpools");
    append_property(m_property_edgeinfomation, headerlabels, groupitem, "bvalid");
    // 创建数据模型
    m_model_edgeinfomation = new MyTableModel(headerlabels.size(),this);

    m_model_edgeinfomation->setHeaderLabels(headerlabels);
    // 创建表格视图
    m_tableView_edgeinfomation = new QTableView(this);
    m_tableView_edgeinfomation->setModel(m_model_edgeinfomation);



    m_tableView_edgeinfomation->horizontalHeader()->setVisible(true);  // 显示水平表头
    //        header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    m_tableView_edgeinfomation->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_edgeinfomation->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_edgeinfomation->horizontalHeader()->setSectionsClickable(true); // 可点击排序

    m_tabWidget->addTab(m_tableView_edgeinfomation, "edges");
    m_select_row.insert(std::make_pair(m_tableView_edgeinfomation, std::make_tuple(0,groupitem)));
    connect(m_tableView_edgeinfomation,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}

void MainWindow::targethandinginfomation_display()
{
    QStringList headerlabels;
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("targethandinginfomation"));//添加组

    headerlabels<<"index";

    append_property(m_property_targethanding, headerlabels, groupitem, "targetindex");
    append_property(m_property_targethanding, headerlabels, groupitem, "fusion_id");
    append_property(m_property_targethanding, headerlabels, groupitem, "bvalid");

    append_property(m_property_targethanding, headerlabels, groupitem, "rt_target_lon");
    append_property(m_property_targethanding, headerlabels, groupitem, "rt_target_lat");
    append_property(m_property_targethanding, headerlabels, groupitem, "rt_target_hgt");
    append_property(m_property_targethanding, headerlabels, groupitem, "rt_target_ref");
    append_property(m_property_targethanding, headerlabels, groupitem, "rt_target_sim_timestamp");
    append_property(m_property_targethanding, headerlabels, groupitem, "speed");
    append_property(m_property_targethanding, headerlabels, groupitem, "roll");
    append_property(m_property_targethanding, headerlabels, groupitem, "pitch");
    append_property(m_property_targethanding, headerlabels, groupitem, "azimuth");
    append_property(m_property_targethanding, headerlabels, groupitem, "bvalid");
    append_property(m_property_targethanding, headerlabels, groupitem, "location_valid_status");



    append_property(m_property_targethanding, headerlabels, groupitem, "threatstatus");
    append_property(m_property_targethanding, headerlabels, groupitem, "threat_begin_timestamp");
    append_property(m_property_targethanding, headerlabels, groupitem, "threatstatus_valid_status");

    append_property(m_property_targethanding, headerlabels, groupitem, "followagents");

    append_property(m_property_targethanding, headerlabels, groupitem, "agentdetects");

    append_property(m_property_targethanding, headerlabels, groupitem, "cognitiveplugins");
    // 创建数据模型
    m_model_targethanding = new MyTableModel(headerlabels.size(),this);

    m_model_targethanding->setHeaderLabels(headerlabels);

    m_pDataSrcItemDelegate_targethanding = new DataSrcItemDelegate(m_model_targethanding,this);
    // 创建表格视图
    m_tableView_targethanding = new QTableView(this);
    m_tableView_targethanding->setModel(m_model_targethanding);
    m_tableView_targethanding->setItemDelegate(m_pDataSrcItemDelegate_targethanding);


    // 设置水平表头
    m_tableView_targethanding->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽


    // 设置水平表头
    m_tableView_targethanding->horizontalHeader()->setVisible(true);  // 显示水平表头
    //    header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    m_tableView_targethanding->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_targethanding->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_targethanding->horizontalHeader()->setSectionsClickable(true); // 可点击排序


    m_tableView_targethanding->show();
    m_tabWidget->addTab(m_tableView_targethanding, "targethanding");
    m_select_row.insert(std::make_pair(m_tableView_targethanding, std::make_tuple(0,groupitem)));
    connect(m_tableView_targethanding,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}


void MainWindow::agents_display()
{
    QStringList headerlabels;
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("agents"));//添加组

    headerlabels<<"index";

    append_property(m_property_agent, headerlabels, groupitem, "agentid");

//    append_property(m_property_agent, headerlabels, groupitem, "rt_target_lon");
//    append_property(m_property_agent, headerlabels, groupitem, "rt_target_lat");
//    append_property(m_property_agent, headerlabels, groupitem, "rt_target_hgt");
//    append_property(m_property_agent, headerlabels, groupitem, "rt_target_ref");
//    append_property(m_property_agent, headerlabels, groupitem, "rt_target_sim_timestamp");
//    append_property(m_property_agent, headerlabels, groupitem, "speed");
//    append_property(m_property_agent, headerlabels, groupitem, "roll");
//    append_property(m_property_agent, headerlabels, groupitem, "pitch");
//    append_property(m_property_agent, headerlabels, groupitem, "azimuth");
//    append_property(m_property_agent, headerlabels, groupitem, "bvalid");

    append_property(m_property_agent, headerlabels, groupitem, "iffcode");
    append_property(m_property_agent, headerlabels, groupitem, "modsig_infos");
    append_property(m_property_agent, headerlabels, groupitem, "modsig_field_infos");
    append_property(m_property_agent, headerlabels, groupitem, "patterndata");
    append_property(m_property_agent, headerlabels, groupitem, "agentdata");
    append_property(m_property_agent, headerlabels, groupitem, "commstackconfig");
    append_property(m_property_agent, headerlabels, groupitem, "m_childs");
    append_property(m_property_agent, headerlabels, groupitem, "m_parents");
    // 创建数据模型
    m_model_agent = new MyTableModel(headerlabels.size(),this);

    m_model_agent->setHeaderLabels(headerlabels);

    m_pDataSrcItemDelegate_agent = new DataSrcItemDelegate(m_model_agent,this);
    // 创建表格视图
    m_tableView_agent = new QTableView(this);
    m_tableView_agent->setModel(m_model_agent);
    m_tableView_agent->setItemDelegate(m_pDataSrcItemDelegate_agent);


    // 设置水平表头
    m_tableView_agent->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽


    // 设置水平表头
    m_tableView_agent->horizontalHeader()->setVisible(true);  // 显示水平表头
    //    header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    m_tableView_agent->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_agent->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_agent->horizontalHeader()->setSectionsClickable(true); // 可点击排序


    m_tableView_agent->show();
    m_tabWidget->addTab(m_tableView_agent, "agent");
    m_select_row.insert(std::make_pair(m_tableView_agent, std::make_tuple(0,groupitem)));
    connect(m_tableView_agent,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}

void MainWindow::simparams_display()
{

    QStringList headerlabels;
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("simparams"));//添加组

    headerlabels<<"index";

    append_property(m_property_simparam, headerlabels, groupitem, "step_speed");
    append_property(m_property_simparam, headerlabels, groupitem, "step_dt");
    append_property(m_property_simparam, headerlabels, groupitem, "step_interval");
    append_property(m_property_simparam, headerlabels, groupitem, "step_freq");
    append_property(m_property_simparam, headerlabels, groupitem, "one_second_sim_step_second");
    append_property(m_property_simparam, headerlabels, groupitem, "utc_timestamp_begin");
    append_property(m_property_simparam, headerlabels, groupitem, "utc_timestamp_cur");
    append_property(m_property_simparam, headerlabels, groupitem, "physics_timestamp");
    append_property(m_property_simparam, headerlabels, groupitem, "sim_timestamp");
    // 创建数据模型
    m_model_simparam = new MyTableModel(headerlabels.size(),this);

    m_model_simparam->setHeaderLabels(headerlabels);
    // 创建表格视图
    m_tableView_simparam = new QTableView(this);
    m_tableView_simparam->setModel(m_model_simparam);



    m_tableView_simparam->horizontalHeader()->setVisible(true);  // 显示水平表头
    //        header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    m_tableView_simparam->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_simparam->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_simparam->horizontalHeader()->setSectionsClickable(true); // 可点击排序

    m_tabWidget->addTab(m_tableView_simparam, "simparams");
    m_select_row.insert(std::make_pair(m_tableView_simparam, std::make_tuple(0,groupitem)));
    connect(m_tableView_simparam,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}

void MainWindow::iffcode_display()
{

    QStringList headerlabels;
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("iffcode"));//添加组
    headerlabels<<"index";

    append_property(m_property_iffcode, headerlabels, groupitem, "iffcode");

    append_property(m_property_iffcode, headerlabels, groupitem, "fusionid");
    append_property(m_property_iffcode, headerlabels, groupitem, "agentids");
    // 创建数据模型
    m_model_iffcode = new MyTableModel(headerlabels.size(),this);

    m_model_iffcode->setHeaderLabels(headerlabels);

    m_pDataSrcItemDelegate_iffcode = new DataSrcItemDelegate(m_model_iffcode,this);
    // 创建表格视图
    m_tableView_iffcode = new QTableView(this);
    m_tableView_iffcode->setModel(m_model_iffcode);
    m_tableView_iffcode->setItemDelegate(m_pDataSrcItemDelegate_iffcode);


    // 设置水平表头
    m_tableView_iffcode->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽


    // 设置水平表头
    m_tableView_iffcode->horizontalHeader()->setVisible(true);  // 显示水平表头
    //    header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    m_tableView_iffcode->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_iffcode->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_iffcode->horizontalHeader()->setSectionsClickable(true); // 可点击排序


    m_tableView_iffcode->show();
    m_tabWidget->addTab(m_tableView_iffcode, "iffcode");
    m_select_row.insert(std::make_pair(m_tableView_iffcode, std::make_tuple(0,groupitem)));
    connect(m_tableView_iffcode,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}

void MainWindow::frametext_display()
{

    QStringList headerlabels;
    QtVariantProperty * groupitem  = m_pVarManager->addProperty(QtVariantPropertyManager::groupTypeId(),QStringLiteral("frametext"));//添加组
    headerlabels<<"index";

    append_property(m_property_frametext, headerlabels, groupitem, "agentIdSnd");
    append_property(m_property_frametext, headerlabels, groupitem, "agentIdRcv");
    append_property(m_property_frametext, headerlabels, groupitem, "cmmstkUsage");
    append_property(m_property_frametext, headerlabels, groupitem, "engineKeyedName");
    append_property(m_property_frametext, headerlabels, groupitem, "frameHexTxt");
    append_property(m_property_frametext, headerlabels, groupitem, "frameHexTxtori");
    // 创建数据模型
    m_model_frametext = new MyTableModel(headerlabels.size(),this);

    m_model_frametext->setHeaderLabels(headerlabels);

//    m_pDataSrcItemDelegate_frametext = new DataSrcItemDelegate(m_model_frametext,this);
    // 创建表格视图
    m_tableView_frametext = new QTableView(this);
    m_tableView_frametext->setModel(m_model_frametext);
//    m_tableView_frametext->setItemDelegate(m_pDataSrcItemDelegate_frametext);


    // 设置水平表头
    m_tableView_frametext->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽


    // 设置水平表头
    m_tableView_frametext->horizontalHeader()->setVisible(true);  // 显示水平表头
    //    header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
    m_tableView_frametext->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽
    //    header->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

    m_tableView_frametext->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
    m_tableView_frametext->horizontalHeader()->setSectionsClickable(true); // 可点击排序


    m_tableView_frametext->show();
    m_tabWidget->addTab(m_tableView_frametext, "frametext");
    m_select_row.insert(std::make_pair(m_tableView_frametext, std::make_tuple(0,groupitem)));
    connect(m_tableView_frametext,&QTableView::doubleClicked,this,&MainWindow::select_row_slot);
}

tagTable * MainWindow::append_debugtable(const UINT64 &agentid)
{
    if(m_debugtables.find(agentid) == m_debugtables.end())
    {
        tagTable _tagTable;
        QStringList headerlabels;
        headerlabels<< "index";

        headerlabels<< "doeconfigsig";
        headerlabels<< "doeinstancesig";
        headerlabels<< "messagecode";
        headerlabels<< "timestamp";
        headerlabels<< "simtime";

        headerlabels<< "content";

        // 创建数据模型
        _tagTable.m_model_ = new MyTableModel(headerlabels.size(),this);

        _tagTable.m_model_->setHeaderLabels(headerlabels);
        // 创建表格视图
        _tagTable.m_tableView_ = new QTableView(this);
        _tagTable.m_tableView_->setModel(_tagTable.m_model_);



        _tagTable.m_tableView_->horizontalHeader()->setVisible(true);  // 显示水平表头
        //        header->setSectionResizeMode(QHeaderView::Stretch); // 自动拉伸列宽
        //    header->setSectionResizeMode(QHeaderView::Interactive); // 自动拉伸列宽
        _tagTable.m_tableView_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents); // 自动拉伸列宽

        _tagTable.m_tableView_->horizontalHeader()->setSortIndicatorShown(true); // 显示排序指示器
        _tagTable.m_tableView_->horizontalHeader()->setSectionsClickable(true); // 可点击排序

        m_tabWidget->addTab(_tagTable.m_tableView_, "debuginfo_"+QString::number(agentid));

        auto tab_index = m_tabWidget->indexOf(_tagTable.m_tableView_);

        m_debug_wgt.insert(std::make_pair(tab_index, std::make_tuple(agentid, _tagTable.m_tableView_)));

        tagItemInfo item1;
        item1.m_vals.push_back("");
        item1.m_vals.push_back("");
        item1.m_vals.push_back("");
        item1.m_vals.push_back("");
        item1.m_vals.push_back("");
        item1.m_vals.push_back("");
        _tagTable.m_model_->add(std::move(item1));

        tagItemInfo item2;
        item2.m_vals.push_back("");
        item2.m_vals.push_back("");
        item2.m_vals.push_back("");
        item2.m_vals.push_back("");
        item2.m_vals.push_back("");
        item2.m_vals.push_back("");
        _tagTable.m_model_->add(std::move(item2));

        tagItemInfo item3;
        item3.m_vals.push_back("");
        item3.m_vals.push_back("");
        item3.m_vals.push_back("");
        item3.m_vals.push_back("");
        item3.m_vals.push_back("");
        item3.m_vals.push_back("");
        _tagTable.m_model_->add(std::move(item3));

        m_debugtables.insert(std::make_pair(agentid,std::move(_tagTable)));
    }
    return &m_debugtables.at(agentid);
}

tagTable *MainWindow::get_debugtable(const UINT64 &agentid)
{
    if(m_debugtables.find(agentid) == m_debugtables.end())
    {
        return append_debugtable(agentid);
    }
    return &m_debugtables.at(agentid);
}

void MainWindow::update_sensingconnections_slot(const gaeacomm::SensingConnection &src)
{

    if(m_model_sensinconnections)
    {
        tagItemInfo item;
        item.m_vals.reserve(30);
        TOSTRING(agnt_aid_);
        TOSTRING(agnt_bid_);
        TOSTRING(modsig_);
        TOSTRING(fldmd_id_);
        TOSTRING(frq_mnv_);
        TOSTRING(frq_sdv_);
        TOSTRING(frq_dst_);
        TOSTRING(frq_scl_);
        TOSTRING(frq_usg_);
        TOSTRING(pwr0_watts_);
        TOSTRING(ppgt_mdl_);
        TOSTRING(direction_pitch_);
        TOSTRING(direction_azimuth_);
        TOSTRING(emgwpty_);
        TOSTRING(sndwpty_);
        TOSTRING(gaingraph_);
        TOSTRING(sndrcv_);
        TOSTRING(alon_);
        TOSTRING(alat_);
        TOSTRING(ahgt_);
        TOSTRING(aref_);
        TOSTRING(asim_timestamp_);
        TOSTRING(blon_);
        TOSTRING(blat_);
        TOSTRING(bhgt_);
        TOSTRING(bref_);
        TOSTRING(bsim_timestamp_);
        TOSTRING(distab_);
        TOSTRING(timestamp_);
        TOSTRING(bvalid_);



        EVENT_KEY_TYPE key_title{src.agnt_bid_, src.agnt_aid_, src.modsig_};
        if(m_dataindex_sensingconnections.find(key_title) == m_dataindex_sensingconnections.end())
        {
            UINT32 rowCount = m_model_sensinconnections->rowCount();
            m_model_sensinconnections->add(std::move(item));
            m_dataindex_sensingconnections.insert(std::make_pair(key_title, rowCount));
        }
        else
        {
            m_model_sensinconnections->update(m_dataindex_sensingconnections.at(key_title), std::move(item));
        }
        if(m_tableView_sensingconnections == m_cur_select_tableview)
        {
            int row = std::get<0>(m_select_row.at(m_tableView_sensingconnections));
            if(m_dataindex_sensingconnections.at(key_title) == row)
            {
                const tagItemInfo& _item = m_model_sensinconnections->get_data()[row];
                for(int i = 0; i < _item.m_vals.size(); i++)
                {
                    m_property_sensingconnections.at(i)->setValue(_item.m_vals.at(i));
                }
            }
        }
    }

}

void MainWindow::update_targetinfomation_slot(const gaeacomm::TargetInformationBase_ex &src)
{

    if(m_model_targetinfomation)
    {
        tagItemInfo item;
        item.m_vals.reserve(15);

        TOSTRING(target_index_);
        TOSTRING(sensor_modsig_id_);
        TOSTRING(sensor_route_id_);
        TOSTRING(sensor_core_id_);
        TOSTRING(agent_bid);
        TOSTRING(rt_target_lon_);
        TOSTRING(rt_target_lat_);
        TOSTRING(rt_target_hgt_);
        TOSTRING(rt_target_ref_);
        TOSTRING(rt_target_sim_timestamp);
        TOSTRING(handling_agnt_ids_hash_key);
        TOSTRING(lifespan_ms_);
        TOSTRING(update_timestamp_);
        TOSTRING(bvalid_);
        STRTOSTRING(iffcode);




        TARGET_KEY _TARGET_KEY{src.target_index_,
                               src.sensor_modsig_id_,
                               src.sensor_core_id_,
                               src.agent_bid,
                               src.iffcode};

        if(m_dataindex_targetinformation.find(_TARGET_KEY) == m_dataindex_targetinformation.end())
        {
            UINT32 rowCount = m_model_targetinfomation->rowCount();
            m_model_targetinfomation->add(std::move(item));
            m_dataindex_targetinformation.insert(std::make_pair(_TARGET_KEY, rowCount));
        }
        else
        {
            m_model_targetinfomation->update(m_dataindex_targetinformation.at(_TARGET_KEY), std::move(item));

        }

        if(m_tableView_targetinfomation == m_cur_select_tableview)
        {
            int row = std::get<0>(m_select_row.at(m_tableView_targetinfomation));
            if(m_dataindex_targetinformation.at(_TARGET_KEY) == row)
            {
                const tagItemInfo& _item = m_model_targetinfomation->get_data()[row];
                for(int i = 0; i < _item.m_vals.size(); i++)
                {
                    m_property_targetinfomation.at(i)->setValue(_item.m_vals.at(i));
                }
            }
        }
    }
}

void MainWindow::update_edgeinfomation_slot(const gaeacomm::EdgeInformation &src)
{

    if(m_model_edgeinfomation)
    {

        auto appenditem=[&](const EDGE_KEY &_key, tagItemInfo&& _item)
        {
            if(m_dataindex_edgeinformation.find(_key) == m_dataindex_edgeinformation.end())
            {
                UINT32 rowCount = m_model_edgeinfomation->rowCount();
                m_model_edgeinfomation->add(std::move(_item));
                m_dataindex_edgeinformation.insert(std::make_pair(_key, rowCount));
            }
            else
            {
                m_model_edgeinfomation->update(m_dataindex_edgeinformation.at(_key), std::move(_item));
            }

            int row = std::get<0>(m_select_row.at(m_tableView_edgeinfomation));

            if(m_tableView_edgeinfomation == m_cur_select_tableview && m_dataindex_edgeinformation.at(_key) == row)
            {
                const tagItemInfo& _item = m_model_edgeinfomation->get_data()[row];
                for(int i = 0; i < _item.m_vals.size(); i++)
                {
                    m_property_edgeinfomation.at(i)->setValue(_item.m_vals.at(i));
                }
            }

        };
        {
            tagItemInfo item;
            item.m_vals.reserve(19);
            TOSTRING(n1);
            TOSTRING(n2);
            item.m_vals.push_back("true");
            item.m_vals.push_back("true");
            item.m_vals.push_back("false");
            TOSTRING(tmplmodsig);
            TOSTRING(modsig_id);
            TOSTRING(snr);
            TOSTRING(sinr);
            TOSTRING(frqusage);
            STRTOSTRING(b_iffcode);
            STRTOSTRING(a_iffcode);
            STRTOSTRING(b_clustercodes);
            STRTOSTRING(a_clustercodes);
            TOSTRING(bandwidth);
            TOSTRING(transfreqhzbtmp);
            STRTOSTRING(vardefs);
            STRTOSTRING(varpools);
            TOSTRING(bvalid);


            EDGE_KEY positive_key{src.n1, src.n2, true, 0};
            appenditem(positive_key,std::move(item));
        }
//        {

//            tagItemInfo item;
//            item.m_vals.reserve(19);
//            TOSTRING(n2);
//            TOSTRING(n1);
//            item.m_vals.push_back("false");
//            item.m_vals.push_back("false");
//            item.m_vals.push_back("true");
//            TOSTRING(tmplmodsig);
//            TOSTRING(modsig_id);
//            TOSTRING(snr);
//            TOSTRING(sinr);
//            TOSTRING(frqusage);
//            STRTOSTRING(b_iffcode);
//            STRTOSTRING(a_iffcode);
//            STRTOSTRING(b_clustercodes);
//            STRTOSTRING(a_clustercodes);
//            TOSTRING(bandwidth);
//            TOSTRING(transfreqhzbtmp);
//            STRTOSTRING(vardefs);
//            STRTOSTRING(varpools);
//            TOSTRING(bvalid);



//            EDGE_KEY negative_key{src.n2, src.n1, false, 0};
//            appenditem(negative_key,std::move(item));
//        }
    }

}

void MainWindow::update_targethanding_slot(const TARGETHANDING_KEY &src)
{
    auto appenditem=[&](const TARGETHANDING_KEY &_key, tagItemInfo&& _item)
    {
        if(m_dataindex_targethandings.find(_key) == m_dataindex_targethandings.end())
        {
            UINT32 rowCount = m_model_targethanding->rowCount();
            m_model_targethanding->add(std::move(_item));
            m_dataindex_targethandings.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_targethanding->update(m_dataindex_targethandings.at(_key), std::move(_item));
        }

        int row = std::get<0>(m_select_row.at(m_tableView_targethanding));

        if(m_tableView_targethanding == m_cur_select_tableview && m_dataindex_targethandings.at(_key) == row)
        {
            const tagItemInfo& _item = m_model_targethanding->get_data()[row];
            for(int i = 0; i < _item.m_vals.size(); i++)
            {
                m_property_targethanding.at(i)->setValue(_item.m_vals.at(i));
            }
        }

    };
    std::vector<TARGETHANDING_KEY> querytargethandingids;
    querytargethandingids.push_back(src);
    gaeacomm::TARGETHANDING_INFOS target_handings = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_handleinfos(querytargethandingids);
    if(!target_handings.empty())
    {
        auto target_handings_itor = target_handings.begin();
        while(target_handings_itor != target_handings.end())
        {
            gaeacomm::targethandinghandleinfo & info = target_handings_itor->second;
            tagItemInfo _item;

            _item.m_vals.push_back(QString::number(target_handings_itor->first.target_index));
            _item.m_vals.push_back(QString::number(target_handings_itor->first.fusion_id));
            _item.m_vals.push_back(info.bvalid?"true":"false");

            _item.m_vals.push_back(QString::number(std::get<0>(info.location).rt_target_lon_));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).rt_target_lat_));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).rt_target_hgt_));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).rt_target_ref_));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).rt_target_sim_timestamp));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).speed));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).roll));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).pitch));
            _item.m_vals.push_back(QString::number(std::get<0>(info.location).azimuth));
            _item.m_vals.push_back(std::get<0>(info.location).bvalid_?"true":"false");
            _item.m_vals.push_back(std::get<1>(info.location)?"true":"false");

            _item.m_vals.push_back(QString::fromStdString(std::get<0>(info.threatstatus)));
            _item.m_vals.push_back(QString::number(std::get<1>(info.threatstatus)));
            _item.m_vals.push_back(std::get<2>(info.threatstatus)?"true":"false");


            QString followagentsstr;

            for(auto itor = info.followagents.begin(); itor != info.followagents.end(); itor++)
            {
                followagentsstr += QString("id:%1 bvalid:%2\n").arg(itor->first).arg(itor->second);
            }
            _item.m_vals.push_back(followagentsstr);

            QString agentdetectstr;

            for(auto itor = info.agentdetects.begin(); itor != info.agentdetects.end(); itor++)
            {
                agentdetectstr += QString("id:%1 iffcode:%2 bvalid:%3\n").arg(itor->first).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.m_vals.push_back(agentdetectstr);

            QString cognitivepluginsstr;

            for(auto itor = info.cognitiveplugins.begin(); itor != info.cognitiveplugins.end(); itor++)
            {
                cognitivepluginsstr += QString("pluginname:%1 pluginreason:%2 bvalid:%3\n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.m_vals.push_back(cognitivepluginsstr);

            appenditem(src,std::move(_item));
            target_handings_itor++;
        }
    }
}

void MainWindow::update_agent_slot(const UINT64 &src)
{
    auto appenditem=[&](const UINT64 &_key, tagItemInfo&& _item)
    {
        if(m_dataindex_agents.find(_key) == m_dataindex_agents.end())
        {
            UINT32 rowCount = m_model_agent->rowCount();
            m_model_agent->add(std::move(_item));
            m_dataindex_agents.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_agent->update(m_dataindex_agents.at(_key), std::move(_item));
        }

        int row = std::get<0>(m_select_row.at(m_tableView_agent));

        if(m_tableView_agent == m_cur_select_tableview && m_dataindex_agents.at(_key) == row)
        {
            const tagItemInfo& _item = m_model_agent->get_data()[row];
            for(int i = 0; i < _item.m_vals.size(); i++)
            {
                m_property_agent.at(i)->setValue(_item.m_vals.at(i));
            }
        }

    };

    std::optional<gaeacomm::agentinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_info(src);

//    std::optional<gaeacomm::LocationInformationBase> location = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_location(src);
    if(_agent.has_value() /*&& location.has_value()*/)
    {
        gaeacomm::agentinfo& agentinfo = _agent.value();
        tagItemInfo _item;

        _item.m_vals.push_back(QString::number(src));

//        _item.m_vals.push_back(QString::number(location.value().rt_target_lon_));
//        _item.m_vals.push_back(QString::number(location.value().rt_target_lat_));
//        _item.m_vals.push_back(QString::number(location.value().rt_target_hgt_));
//        _item.m_vals.push_back(QString::number(location.value().rt_target_ref_));
//        _item.m_vals.push_back(QString::number(location.value().rt_target_sim_timestamp));
//        _item.m_vals.push_back(QString::number(location.value().speed));
//        _item.m_vals.push_back(QString::number(location.value().roll));
//        _item.m_vals.push_back(QString::number(location.value().pitch));
//        _item.m_vals.push_back(QString::number(location.value().azimuth));
//        _item.m_vals.push_back(location.value().bvalid_?"true":"false");


//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");
//        _item.m_vals.push_back("");

        _item.m_vals.push_back(QString::fromStdString(agentinfo.iffcode));


        QString modsig_infos;

        for(auto itor = agentinfo.modsig_infos.begin(); itor != agentinfo.modsig_infos.end(); itor++)
        {
            modsig_infos += QString("id:%1 val:%2\n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(std::get<0>(itor->second)));
        }
        _item.m_vals.push_back(modsig_infos);

        QString modsig_field_infos;

        for(auto itor = agentinfo.modsig_field_infos.begin(); itor != agentinfo.modsig_field_infos.end(); itor++)
        {
            modsig_field_infos+= QString("id:%1 val:%2 n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.m_vals.push_back(modsig_field_infos);

        _item.m_vals.push_back(QString::fromStdString(agentinfo.patterndata));

        _item.m_vals.push_back(QString::fromStdString(agentinfo.agentdata));

        _item.m_vals.push_back(QString::fromStdString(agentinfo.commstackconfig));

        QString _childs;

        for(auto itor = agentinfo.m_childs.begin(); itor != agentinfo.m_childs.end(); itor++)
        {
            _childs+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.m_vals.push_back(_childs);


        QString _parents;

        for(auto itor = agentinfo.m_parents.begin(); itor != agentinfo.m_parents.end(); itor++)
        {
            _parents+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.m_vals.push_back(_parents);

        appenditem(src,std::move(_item));

    }
}

void MainWindow::update_simparams_slot()
{

    if(m_model_simparam)
    {
        tagItemInfo item;
        auto simparam_ = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
        item.m_vals.push_back(QString::number(simparam_.step_speed));
        item.m_vals.push_back(QString::number(simparam_.step_dt));
        item.m_vals.push_back(QString::number(simparam_.step_interval));
        item.m_vals.push_back(QString::number(simparam_.step_freq));
        item.m_vals.push_back(QString::number(simparam_.one_second_sim_step_second));
        item.m_vals.push_back(QString::number(simparam_.utc_timestamp_begin));
        item.m_vals.push_back(QString::number(simparam_.utc_timestamp_cur));
        item.m_vals.push_back(QString::number(simparam_.physics_timestamp));
        item.m_vals.push_back(QString::number(simparam_.sim_timestamp));


        UINT32 rowCount = m_model_simparam->rowCount();
        if(rowCount == 0)
        {
            m_model_simparam->add(std::move(item));
        }
        else
        {
            m_model_simparam->update(0, std::move(item));
        }

        if(m_tableView_simparam == m_cur_select_tableview && 0 == std::get<0>(m_select_row.at(m_tableView_agent)))
        {
            const tagItemInfo& _item = m_model_simparam->get_data()[0];
            for(int i = 0; i < _item.m_vals.size(); i++)
            {
                m_property_simparam.at(i)->setValue(_item.m_vals.at(i));
            }
        }
    }
}

void MainWindow::update_iffcode_slot(const std::string& src)
{

    auto appenditem=[&](const std::string &_key, tagItemInfo&& _item)
    {
        if(m_dataindex_iffcodes.find(_key) == m_dataindex_iffcodes.end())
        {
            UINT32 rowCount = m_model_iffcode->rowCount();
            m_model_iffcode->add(std::move(_item));
            m_dataindex_iffcodes.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_iffcode->update(m_dataindex_iffcodes.at(_key), std::move(_item));
        }

        int row = std::get<0>(m_select_row.at(m_tableView_iffcode));

        if(m_tableView_iffcode == m_cur_select_tableview && m_dataindex_iffcodes.at(_key) == row)
        {
            const tagItemInfo& _item = m_model_iffcode->get_data()[row];
            for(int i = 0; i < _item.m_vals.size(); i++)
            {
                m_property_iffcode.at(i)->setValue(_item.m_vals.at(i));
            }
        }
    };

    std::optional<gaeacomm::iffcodeinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(src);
    if(_agent.has_value())
    {
        gaeacomm::iffcodeinfo& iffcodeinfo = _agent.value();
        tagItemInfo _item;

        _item.m_vals.push_back(QString::fromStdString(src));

        _item.m_vals.push_back(QString::number(iffcodeinfo.fusion_id));

        QString iff_agentss;

        for(auto itor = iffcodeinfo.iff_agents.begin(); itor != iffcodeinfo.iff_agents.end(); itor++)
        {
            iff_agentss += QString("id:%1 \n").arg(itor->first);
        }
        _item.m_vals.push_back(iff_agentss);


        appenditem(src,std::move(_item));

    }
}

void MainWindow::update_frametext_slot(const QString &agentIdSnd, const QString &agentIdRcv, const QString &cmmstkUsage, const QString &engineKeyedName, const QString &frameHexTxt, const QString &frameHexTxtori)
{
    if(m_model_frametext)
    {
        tagItemInfo _item;
        _item.m_vals.reserve(6);
        _item.m_vals.push_back(agentIdSnd);
        _item.m_vals.push_back(agentIdRcv);
        _item.m_vals.push_back(cmmstkUsage);
        _item.m_vals.push_back(engineKeyedName);
        _item.m_vals.push_back(frameHexTxt);
        _item.m_vals.push_back(frameHexTxtori);
        FRAMETEXT_KEY_TYPE _key{agentIdSnd.toULongLong(),
                               agentIdRcv.toULongLong(),
                               cmmstkUsage.toStdString(),
                               engineKeyedName.toStdString()};
        if(m_dataindex_frametext.find(_key) == m_dataindex_frametext.end())
        {
            UINT32 rowCount = m_model_frametext->rowCount();
            m_model_frametext->add(std::move(_item));
            m_dataindex_frametext.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_frametext->update(m_dataindex_frametext.at(_key), std::move(_item));
        }        

        int row = std::get<0>(m_select_row.at(m_tableView_frametext));

        if(m_tableView_frametext == m_cur_select_tableview && m_dataindex_frametext.at(_key) == row)
        {
            const tagItemInfo& _item = m_model_frametext->get_data()[row];
            for(int i = 0; i < _item.m_vals.size(); i++)
            {
                m_property_frametext.at(i)->setValue(_item.m_vals.at(i));
            }
        }

    }
}

void MainWindow::update_debug_slot_ex(msg::DebugInfo::msg_Debug_Info_Array* data)
{
    uint64_t packindex = data->packindex();
    for(int k = 0; k < data->debug_info_size(); k++)
    {
        ::msg::DebugInfo::msg_Debug_Info *pmsg_Debug_Info = data->mutable_debug_info(k);

        if(pmsg_Debug_Info)
        {
            const msg::DebugInfo::msg_Debug_Info &pData = *pmsg_Debug_Info;
            INT32 messagecode=pData.messagecode();
            UINT64 agentid = pData.agentid();


            UINT64 timestamp = pData.timestamp();
            QString doeconfigsig = QString::fromStdString(pData.doeconfigsig());
            QString doeinstsignature = QString::fromStdString(pData.doeinstsignature());
            double sim_time = pData.sim_time();

            QString contentstr;
            QHash<QString, QString> contentmap;

            switch (messagecode) {
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_USER_VAR:
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_INTERNAL_VAR:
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
                        contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.int_value());
                        contentmap.insert(QString::fromStdString(dataname), QString::number(pmsg_Debug_Element.int_value()));
                        dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.int_value()));
                    }
                    break;
                    case ::msg::DebugInfo::E_DEBUG_DATATYPE_NUMBER:
                    {
                        contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(pmsg_Debug_Element.double_value());
                        contentmap.insert(QString::fromStdString(dataname), QString::number(pmsg_Debug_Element.double_value()));

                        dvals.insert(std::make_pair(dataname, pmsg_Debug_Element.double_value()));
                    }
                    break;
                    case ::msg::DebugInfo::E_DEBUG_DATATYPE_STRING:
                    {
                        contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.string_value()));
                        contentmap.insert(QString::fromStdString(dataname), QString::fromStdString(pmsg_Debug_Element.string_value()));
                        svals.insert(std::make_pair(dataname, pmsg_Debug_Element.string_value()));
                    }
                    break;
                    case ::msg::DebugInfo::E_DEBUG_DATATYPE_BYTES:
                    {
                        contentstr += QString("[%1 : %2 ]").arg(QString::fromStdString(dataname)).arg(QString::fromStdString(pmsg_Debug_Element.binary_data()));
                        contentmap.insert(QString::fromStdString(dataname), QString::fromStdString(pmsg_Debug_Element.string_value()));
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
                        contentmap.insert(QString::fromStdString(dataname), strlist);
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
                        contentmap.insert(QString::fromStdString(dataname), strlist);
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
                        contentmap.insert(QString::fromStdString(dataname), strlist);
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

                contentstr += QString("[agentkeyword : %1][ismissionable : %2 ][isnavigating : %3 ][working_lifespan_status : %4 ][clear_lifespan_status : %5 ][parentagentid : %6 ][sim_time : %7 ][time_step : %8 ][path_length : %9 ][lon : %10 ][lat : %11 ][amsl : %12 ][ref : %13 ][roll : %14 ][pitch : %15 ][yaw : %16 ][speed : %17 ]")
                                  .arg(QString::fromStdString(pData.agent_pos().agentkeyword()))
                                  .arg(strismissionable)
                                  .arg(strisnavigating)
                                  .arg(working_lifespan_status)
                                  .arg(clear_lifespan_status)
                                  .arg((pData.agent_pos().parent()))
                                  .arg((pData.sim_time()))
                                  .arg((pData.agent_pos().time_step()))
                                  .arg((pData.agent_pos().path_length()))
                                  .arg((pData.agent_pos().longitude()))
                                  .arg((pData.agent_pos().latitude()))
                                  .arg((pData.agent_pos().amsl()))
                                  .arg((pData.agent_pos().ref()))
                                  .arg((pData.agent_pos().roll()))
                                  .arg((pData.agent_pos().pitch()))
                                  .arg((pData.agent_pos().yaw()))
                                  .arg((pData.agent_pos().speed()));

                contentmap.insert("agentkeyword", QString::fromStdString(pData.agent_pos().agentkeyword()));
                contentmap.insert("ismissionable", strismissionable);
                contentmap.insert("working_lifespan_status", working_lifespan_status);
                contentmap.insert("clear_lifespan_status", clear_lifespan_status);
                contentmap.insert("parentagentid", QString::number(pData.agent_pos().parent()));
                contentmap.insert("sim_time", QString::number(pData.sim_time()));
                contentmap.insert("time_step", QString::number(pData.agent_pos().time_step()));
                contentmap.insert("path_length", QString::number(pData.agent_pos().path_length()));
                contentmap.insert("lon", QString::number(pData.agent_pos().longitude()));
                contentmap.insert("lat", QString::number(pData.agent_pos().latitude()));
                contentmap.insert("amsl", QString::number(pData.agent_pos().amsl()));
                contentmap.insert("ref", QString::number(pData.agent_pos().ref()));
                contentmap.insert("roll", QString::number(pData.agent_pos().roll()));
                contentmap.insert("pitch", QString::number(pData.agent_pos().pitch()));
                contentmap.insert("yaw", QString::number(pData.agent_pos().yaw()));
                contentmap.insert("speed", QString::number(pData.agent_pos().speed()));

            }
            break;
            case ::msg::DebugInfo::E_DEBUG_MESSAGECODE_AGENT_SENSOR:
            {
            }
            break;
            default:
                break;
            }


            if(!contentstr.isEmpty())
            {
                update_debug_slot(messagecode,
                                      agentid,
                                      timestamp,
                                      sim_time,
                                      doeconfigsig,
                                      doeinstsignature,
                                      contentstr,
                                      contentmap);
            }
        }
    }
}

void MainWindow::update_debug_slot(const INT32& messagecode,
                                   const UINT64& agentid,
                                   const UINT64& timestamp,
                                   const double &sim_time,
                                   const QString& doeconfigsig,
                                   const QString& doeinstsignature,
                                   const QString& contentstr,
                                   QHash<QString, QString> contentmap)
{
    tagTable *ptagTable = get_debugtable(agentid);

    if(ptagTable)
    {

        if(ptagTable->m_model_)
        {
            tagItemInfo item;

            item.m_vals.push_back(doeconfigsig);
            item.m_vals.push_back(doeinstsignature);
            item.m_vals.push_back(QString::number(messagecode));
            item.m_vals.push_back(QString::number(timestamp));
            item.m_vals.push_back(QString::number(sim_time));

            item.m_vals.push_back(contentstr);
//            if(ptagTable->m_model_->getCount() == 0)
//            {
//                ptagTable->m_model_->add(std::move(item));
//            }
//            else
//            {
//                ptagTable->m_model_->update(0, std::move(item));
//            }

            ptagTable->m_model_->update(messagecode-1, std::move(item));

            auto _debug_infomap_itor = m_debug_infomap.find(agentid);

            if(_debug_infomap_itor == m_debug_infomap.end())
            {
                std::unordered_map<int, QHash<QString, QString>> mes;
                mes.insert(std::make_pair((int)messagecode, std::move(contentmap)));
                m_debug_infomap.insert(std::make_pair(agentid, std::move(mes)));
            }
            else
            {
                std::unordered_map<int, QHash<QString, QString>>& mes = _debug_infomap_itor->second;
                auto mes_itor = mes.find((int)messagecode);
                if(mes_itor == mes.end())
                {
                    mes.insert(std::make_pair((int)messagecode, std::move(contentmap)));
                }
                else
                {
                    QHash<QString, QString> & oldhashmap = mes_itor->second;
                    auto new_itor = contentmap.begin();
                    while(new_itor != contentmap.end())
                    {
                        auto existitor = oldhashmap.find(new_itor.key());
                        if(existitor != oldhashmap.end())
                        {
                            existitor.value() = new_itor.value();
                        }
                        else
                        {
                            oldhashmap.insert(new_itor.key(), new_itor.value());
                        }
                        new_itor++;
                    }
                }
            }
            if(m_show_debug_agentid == agentid)
            {
                update_debuginf_property(m_show_debug_agentid, messagecode);
            }
        }
    }
}


void MainWindow::select_row_slot(const QModelIndex &index)
{
    auto itor = m_select_row.find(m_cur_select_tableview);
    if(itor != m_select_row.end())
    {
        int row = index.row();
        std::get<0>(itor->second) = row;
    }
}

void MainWindow::currentChanged_slot(int index)
{
    auto old_m_cur_select_tableview = m_cur_select_tableview;
    m_cur_select_tableview = m_tabWidget->currentWidget();
    if(old_m_cur_select_tableview != m_cur_select_tableview)
    {
        auto itor = m_select_row.find(m_cur_select_tableview);
        if(itor != m_select_row.end())
        {
            m_pQtTreePropertyBrowser->clear();
            m_pQtTreePropertyBrowser->addProperty(std::get<1>(itor->second));
            m_show_debug_agentid = 0;
        }
        else
        {
            auto _dbg_itor = m_debug_wgt.find(index);
            if(_dbg_itor != m_debug_wgt.end())
            {
                m_pQtTreePropertyBrowser->clear();
                const UINT64 &agentid = std::get<0>(_dbg_itor->second);
                m_pQtTreePropertyBrowser->addProperty(m_debug_groupitem1);
                m_pQtTreePropertyBrowser->addProperty(m_debug_groupitem2);
                m_pQtTreePropertyBrowser->addProperty(m_debug_groupitem3);
                update_debuginf_property(agentid, -1);
            }
        }
    }
}


