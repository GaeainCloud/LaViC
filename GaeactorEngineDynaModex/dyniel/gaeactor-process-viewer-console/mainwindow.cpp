#include "mainwindow.h"
#ifdef defined(Q_OS_LINUX)
#include "runningmodeconfig.h"
#include "settingsconfig.h"




MainWindow::MainWindow()
    : m_win(nullptr),
    m_model_sensinconnections(nullptr),
    m_model_targetinfomation(nullptr),
    m_model_edgeinfomation(nullptr),
    m_model_targethanding(nullptr),
    m_model_agent(nullptr),
    m_model_simparam(nullptr),
    m_model_iffcode(nullptr),
    m_model_frametext(nullptr),
    m_show_table(0)
{    
    m_win = new Window();
    initTableWindow(m_win);

    sensingconnections_display();
    edgeinfomation_display();
    targetinfomation_display();
    targethandinginfomation_display();
    agents_display();
    simparams_display();
    iffcode_display();
    frametext_display();
    init();
    change(5);
}

MainWindow::~MainWindow()
{
    if(m_win)
    {
        clearTableWindow(m_win);
        destroyTableWindow(m_win);
        delete m_win;
    }
}



void MainWindow::change(int win)
{
    clear();
    clearTableWindow(m_win);
    m_show_table = win;
    switch (win) {
    case 0:
    {
        if(m_model_sensinconnections)
        {
            m_model_sensinconnections->drawTable_win(m_win->win);
        }
    }break;
    case 1:
    {
        if(m_model_targetinfomation)
        {
            m_model_targetinfomation->drawTable_win(m_win->win);
        }
    }break;
    case 2:
    {
        if(m_model_edgeinfomation)
        {
            m_model_edgeinfomation->drawTable_win(m_win->win);
        }
    }break;
    case 3:
    {
        if(m_model_targethanding)
        {
            m_model_targethanding->drawTable_win(m_win->win);
        }
    }break;
    case 4:
    {
        if(m_model_agent)
        {
            m_model_agent->drawTable_win(m_win->win);
        }
    }break;
    case 5:
    {
        if(m_model_simparam)
        {
            m_model_simparam->drawTable_win(m_win->win);
        }
    }break;
    case 6:
    {
        if(m_model_iffcode)
        {
            m_model_iffcode->drawTable_win(m_win->win);
        }
    }break;
    case 7:
    {
        if(m_model_frametext)
        {
            m_model_frametext->drawTable_win(m_win->win);
        }
    }break;
    default:
        break;
    }
    wrefresh(m_win->win);
}

void MainWindow::init()
{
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


    }
}





void MainWindow::subscribe_updateSensingGraph_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection_array *pData)
{
    ::msg::ProcessTransInfo::msg_SensingConnection_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->sensingconnections_size(); i++)
        {
            this->subscribe_updateSensingGraph_callback(channel_info, pmsg->mutable_sensingconnections(i));
        }
    }
}

void MainWindow::subscribe_updateTargetInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetInformationBase_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targetinformationbases_size(); i++)
        {
            this->subscribe_updateTargetInfoList_callback(channel_info, pmsg->mutable_targetinformationbases(i));
        }
    }

}

void MainWindow::subscribe_updateEdgeInfoList_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation_array *pData)
{
    ::msg::ProcessTransInfo::msg_EdgeInformation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->edgeinformations_size(); i++)
        {
            this->subscribe_updateEdgeInfoList_callback(channel_info, pmsg->mutable_edgeinformations(i));
        }
    }
}

void MainWindow::subscribe_TargetHandingInformation_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_content_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targethandinginformation_contents_size(); i++)
        {
            this->subscribe_TargetHandingInformation_content_callback(channel_info, pmsg->mutable_targethandinginformation_contents(i));
        }
    }
}

void MainWindow::subscribe_TargetHandingInformation_threatstatus_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targethandinginformation_threatstatuss_size(); i++)
        {
            this->subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pmsg->mutable_targethandinginformation_threatstatuss(i));
        }
    }

}

void MainWindow::subscribe_TargetHandingInformation_agentdetect_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targethandinginformation_agentdetcts_size(); i++)
        {
            this->subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pmsg->mutable_targethandinginformation_agentdetcts(i));
        }
    }

}

void MainWindow::subscribe_TargetHandingInformation_followagent_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targethandinginformation_followagents_size(); i++)
        {
            this->subscribe_TargetHandingInformation_followagent_callback(channel_info, pmsg->mutable_targethandinginformation_followagents(i));
        }
    }

}

void MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pData)
{
    ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->targethandinginformation_cognitiveplugins_size(); i++)
        {
            this->subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pmsg->mutable_targethandinginformation_cognitiveplugins(i));
        }
    }

}


void MainWindow::subscribe_Agent_content_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentInfo_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentInfo_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentInfo_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->msg_agentinfos_size(); i++)
        {
            this->subscribe_Agent_content_callback(channel_info, pmsg->mutable_msg_agentinfos(i));
        }
    }

}

void MainWindow::subscribe_Agent_location_Array_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_AgentLocation_array *pData)
{
    ::msg::ProcessTransInfo::msg_AgentLocation_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_AgentLocation_array *>(pData);
    if(pmsg)
    {
        for(int i = 0; i < pmsg->agentlocations_size(); i++)
        {
            this->subscribe_Agent_location_callback(channel_info, pmsg->mutable_agentlocations(i));
        }
    }
}
void MainWindow::subscribe_updateSensingGraph_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SensingConnection *pData)
{
    //    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateSensingGraph_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_SensingConnection *pmsg = const_cast<::msg::ProcessTransInfo::msg_SensingConnection *>(pData);
    if(pmsg)
    {
        gaeacomm::SensingConnection src;
        gaeacomm::GaeaComm::getInstance().conn_channel().SensingConnectionDeSerializeProto(src,pmsg);
        update_sensingconnections_slot(src);
    }

}

void MainWindow::subscribe_updateTargetInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetInformationBase *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateTargetInfoList_callback(channel_info, pData);
    ::msg::ProcessTransInfo::msg_TargetInformationBase *pmsg = const_cast<::msg::ProcessTransInfo::msg_TargetInformationBase *>(pData);

    if(pmsg)
    {
        gaeacomm::TargetInformationBase_ex src;
        gaeacomm::GaeaComm::getInstance().conn_channel().TargetInformationBase_exDeSerializeProto(src,pmsg);
        update_targetinfomation_slot(src);

        {
            TARGETHANDING_KEY _TARGETHANDING_KEY{pData->target_index_(), pData->handling_agnt_ids_hash_key()};
            update_targethanding_slot(_TARGETHANDING_KEY);
        }
    }
}

void MainWindow::subscribe_TargetHandingInformation_content_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_content *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_content_callback(channel_info, pData);

    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        update_targethanding_slot(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_threatstatus_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_threatstatus *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_threatstatus_callback(channel_info, pData);
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        update_targethanding_slot(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_agentdetect_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_agentdetct *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_agentdetect_callback(channel_info, pData);
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        update_targethanding_slot(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_followagent_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_followagent *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_followagent_callback(channel_info, pData);
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        update_targethanding_slot(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_TargetHandingInformation_cognitiveplugin_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_TargetHandingInformation_cognitiveplugin *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_TargetHandingInformation_cognitiveplugin_callback(channel_info, pData);
    {
        TARGETHANDING_KEY _TARGETHANDING_KEY{pData->targetindex(), pData->handling_agnt_ids_hash_key()};
        update_targethanding_slot(_TARGETHANDING_KEY);
    }
}

void MainWindow::subscribe_updateEdgeInfoList_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_EdgeInformation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_updateEdgeInfoList_callback(channel_info, pData);

    ::msg::ProcessTransInfo::msg_EdgeInformation *pmsg = const_cast<::msg::ProcessTransInfo::msg_EdgeInformation *>(pData);


    {
        gaeacomm::EdgeInformation src;
        gaeacomm::GaeaComm::getInstance().conn_channel().EdgeInformationDeSerializeProto(src,pmsg);
        update_edgeinfomation_slot(src);
    }

}

void MainWindow::subscribe_Agent_content_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentInfo *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_content_callback(channel_info, pData);

    {
        update_agent_slot(pData->agntid_());
    }
}

void MainWindow::subscribe_Agent_location_callback(const COMM_CHANNEL_INFO &channel_info, const msg::ProcessTransInfo::msg_AgentLocation *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Agent_location_callback(channel_info, pData);

    {
        update_agent_slot(pData->agntid_());
    }
}

void MainWindow::subscribe_Simparams_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_SimParams *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Simparams_callback(channel_info, pData);

    {
        update_simparams_slot();
    }
}

void MainWindow::subscribe_Iffcode_callback(const COMM_CHANNEL_INFO & channel_info, const ::msg::ProcessTransInfo::msg_Iffcode *pData)
{
    gaeacomm::GaeaComm::getInstance().conn_channel().subscribe_Iffcode_callback(channel_info, pData);
    {
        update_iffcode_slot(pData->iffcode());
    }
}

void MainWindow::subscribe_frametext_callback(const COMM_CHANNEL_INFO &channel_info, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pData)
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
                    update_frametext_slot(QString::number(pmsg_CommStackFrameElement->fromagentid()),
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

#define TOSTRING(VARNAME) \
item.push_back(QString::number(src.VARNAME).toStdString());

#define STRTOSTRING(VARNAME) \
item.push_back(src.VARNAME);

void MainWindow::sensingconnections_display()
{
    m_model_sensinconnections = new ConsoleTable({"agnt_aid",
                                              "agnt_bid",
                                              "modsig",
                                              "fldmd_id",
                                              "frq_mnv",
                                              "frq_sdv",
                                              "frq_dst",
                                              "frq_scl",
                                              "frq_usg",
                                              "pwr0_watts",
                                              "ppgt_mdl",
                                              "direction_pitch",
                                              "direction_azimuth",
                                              "emgwpty",
                                              "sndwpty",
                                              "gaingraph",
                                              "sndrcv",
                                              "alon",
                                              "alat",
                                              "ahgt",
                                              "aref",
                                              "asim_timestamp",
                                              "blon",
                                              "blat",
                                              "bhgt",
                                              "bref",
                                              "bsim_timestamp",
                                              "distab",
                                              "timestamp",
                                              "bvalid"});

}

void MainWindow::targetinfomation_display()
{
    m_model_targetinfomation = new ConsoleTable({"target_index",
                                                 "sensor_modsig_id",
                                                 "sensor_route_id",
                                                 "sensor_core_id",
                                                 "agent_bid",
                                                 "rt_target_lon",
                                                 "rt_target_lat",
                                                 "rt_target_hgt",
                                                 "rt_target_ref",
                                                 "rt_target_sim_timestamp",
                                                 "handling_agnt_ids_hash_key",
                                                 "lifespan_ms",
                                                 "update_timestamp",
                                                 "bvalid",
                                                 "iffcode"});

}

void MainWindow::edgeinfomation_display()
{
    // 创建数据模型
    m_model_edgeinfomation = new ConsoleTable({"n1",
                                               "n2",
                                               "bpositive",
                                               "n1status",
                                               "n2status",
                                               "tmplmodsig",
                                               "modsig_id",
                                               "snr",
                                               "sinr",
                                               "frqusage",
                                               "b_iffcode",
                                               "a_iffcode",
                                               "b_clustercodes",
                                               "a_clustercodes",
                                               "bandwidth",
                                               "transfreqhzbtmp",
                                               "vardefs",
                                               "varpools",
                                               "bvalid"});
}

void MainWindow::targethandinginfomation_display()
{
    // 创建数据模型
    m_model_targethanding = new ConsoleTable({"targetindex",
                                              "fusion_id",
                                              "bvalid",

                                              "rt_target_lon",
                                              "rt_target_lat",
                                              "rt_target_hgt",
                                              "rt_target_ref",
                                              "rt_target_sim_timestamp",
                                              "speed",
                                              "roll",
                                              "pitch",
                                              "azimuth",
                                              "bvalid",
                                              "location_valid_status",

                                              "threatstatus",
                                              "threat_begin_timestamp",
                                              "threatstatus_valid_status",

                                              "followagents",

                                              "agentdetects",

                                              "cognitiveplugins"});
}


void MainWindow::agents_display()
{
    // 创建数据模型
    m_model_agent = new ConsoleTable({"agentid",

                                      "rt_target_lon",
                                      "rt_target_lat",
                                      "rt_target_hgt",
                                      "rt_target_ref",
                                      "rt_target_sim_timestamp",
                                      "speed",
                                      "roll",
                                      "pitch",
                                      "azimuth",
                                      "bvalid",

                                      "iffcode",
                                      "modsig_infos",
                                      "modsig_field_infos",
                                      "patterndata",
                                      "agentdata",
                                      "commstackconfig",
                                      "m_childs",
                                      "m_parents"});
}

void MainWindow::simparams_display()
{
    // 创建数据模型
    m_model_simparam = new ConsoleTable({"step_speed",
                                         "step_dt",
                                         "step_interval",
                                         "step_freq",
                                         "one_second_sim_step_second",
                                         "utc_timestamp_begin",
                                         "utc_timestamp_cur",
                                         "physics_timestamp",
                                         "sim_timestamp"});
}

void MainWindow::iffcode_display()
{
    // 创建数据模型
    m_model_iffcode = new ConsoleTable({"iffcode",
                                        "fusionid",
                                        "agentids"});

}

void MainWindow::frametext_display()
{
        // 创建数据模型
    m_model_frametext = new ConsoleTable({

                                          "agentIdSnd",
                                          "agentIdRcv",
                                          "cmmstkUsage",
                                          "engineKeyedName",
                                          "frameHexTxt",
                                          "frameHexTxtori"});
}




void MainWindow::update_sensingconnections_slot(const gaeacomm::SensingConnection &src)
{

    if(m_model_sensinconnections)
    {
        std::vector<std::string> item;
        item.reserve(30);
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
            m_model_sensinconnections->addRow_ex(std::move(item));
            m_dataindex_sensingconnections.insert(std::make_pair(key_title, rowCount));
        }
        else
        {
            m_model_sensinconnections->updateRow_ex(m_dataindex_sensingconnections.at(key_title), std::move(item));
        }
        if(m_show_table == 0)
        {
            clearTableWindow(m_win);
            m_model_sensinconnections->drawTable_win(m_win->win);
            wrefresh(m_win->win);
        }
    }
}

void MainWindow::update_targetinfomation_slot(const gaeacomm::TargetInformationBase_ex &src)
{

    if(m_model_targetinfomation)
    {
        std::vector<std::string> item;
        item.reserve(15);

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
            m_model_targetinfomation->addRow_ex(std::move(item));
            m_dataindex_targetinformation.insert(std::make_pair(_TARGET_KEY, rowCount));
        }
        else
        {
            m_model_targetinfomation->updateRow_ex(m_dataindex_targetinformation.at(_TARGET_KEY), std::move(item));
        }
        if(m_show_table == 1)
        {
            clearTableWindow(m_win);
            m_model_targetinfomation->drawTable_win(m_win->win);
            wrefresh(m_win->win);
        }
    }
}

void MainWindow::update_edgeinfomation_slot(const gaeacomm::EdgeInformation &src)
{

        if(m_model_edgeinfomation)
        {

            auto appenditem=[&](const EDGE_KEY &_key, std::vector<std::string>&& _item)
            {
                if(m_dataindex_edgeinformation.find(_key) == m_dataindex_edgeinformation.end())
                {
                    UINT32 rowCount = m_model_edgeinfomation->rowCount();
                    m_model_edgeinfomation->addRow_ex(std::move(_item));
                    m_dataindex_edgeinformation.insert(std::make_pair(_key, rowCount));
                }
                else
                {
                    m_model_edgeinfomation->updateRow_ex(m_dataindex_edgeinformation.at(_key), std::move(_item));
                }

            };
            {
                std::vector<std::string> item;
                item.reserve(19);
                TOSTRING(n1);
                TOSTRING(n2);
                item.push_back("true");
                item.push_back("true");
                item.push_back("false");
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

    //            std::vector<std::string> item;
    //            item.reserve(19);
    //            TOSTRING(n2);
    //            TOSTRING(n1);
    //            item.push_back("false");
    //            item.push_back("false");
    //            item.push_back("true");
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

            if(m_show_table == 2)
            {
                clearTableWindow(m_win);
                m_model_edgeinfomation->drawTable_win(m_win->win);
                wrefresh(m_win->win);
            }
        }
}

void MainWindow::update_targethanding_slot(const TARGETHANDING_KEY &src)
{
    auto appenditem=[&](const TARGETHANDING_KEY &_key, std::vector<std::string>&& _item)
    {
        if(m_dataindex_targethandings.find(_key) == m_dataindex_targethandings.end())
        {
            UINT32 rowCount = m_model_targethanding->rowCount();
            m_model_targethanding->addRow_ex(std::move(_item));
            m_dataindex_targethandings.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_targethanding->updateRow_ex(m_dataindex_targethandings.at(_key), std::move(_item));
        }

        if(m_show_table == 3)
        {
                clearTableWindow(m_win);
                m_model_targethanding->drawTable_win(m_win->win);
                wrefresh(m_win->win);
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
            std::vector<std::string> _item;

            _item.push_back(QString::number(target_handings_itor->first.target_index).toStdString());
            _item.push_back(QString::number(target_handings_itor->first.fusion_id).toStdString());
            _item.push_back(info.bvalid?"true":"false");

            _item.push_back(QString::number(std::get<0>(info.location).rt_target_lon_).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).rt_target_lat_).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).rt_target_hgt_).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).rt_target_ref_).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).rt_target_sim_timestamp).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).speed).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).roll).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).pitch).toStdString());
            _item.push_back(QString::number(std::get<0>(info.location).azimuth).toStdString());
            _item.push_back(std::get<0>(info.location).bvalid_?"true":"false");
            _item.push_back(std::get<1>(info.location)?"true":"false");

            _item.push_back(std::get<0>(info.threatstatus));
            _item.push_back(QString::number(std::get<1>(info.threatstatus)).toStdString());
            _item.push_back(std::get<2>(info.threatstatus)?"true":"false");


            QString followagentsstr;

            for(auto itor = info.followagents.begin(); itor != info.followagents.end(); itor++)
            {
            followagentsstr += QString("id:%1 bvalid:%2\n").arg(itor->first).arg(itor->second);
            }
            _item.push_back(followagentsstr.toStdString());

            QString agentdetectstr;

            for(auto itor = info.agentdetects.begin(); itor != info.agentdetects.end(); itor++)
            {
            agentdetectstr += QString("id:%1 iffcode:%2 bvalid:%3\n").arg(itor->first).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.push_back(agentdetectstr.toStdString());

            QString cognitivepluginsstr;

            for(auto itor = info.cognitiveplugins.begin(); itor != info.cognitiveplugins.end(); itor++)
            {
            cognitivepluginsstr += QString("pluginname:%1 pluginreason:%2 bvalid:%3\n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(std::get<0>(itor->second))).arg(std::get<1>(itor->second));
            }
            _item.push_back(cognitivepluginsstr.toStdString());

            appenditem(src,std::move(_item));
            target_handings_itor++;
        }
    }
}

void MainWindow::update_agent_slot(const UINT64 &src)
{
    auto appenditem=[&](const UINT64 &_key, std::vector<std::string>&& _item)
    {
        if(m_dataindex_agents.find(_key) == m_dataindex_agents.end())
        {
            UINT32 rowCount = m_model_agent->rowCount();
            m_model_agent->addRow_ex(std::move(_item));
            m_dataindex_agents.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_agent->updateRow_ex(m_dataindex_agents.at(_key), std::move(_item));
        }
        if(m_show_table == 4)
        {
                clearTableWindow(m_win);
                m_model_agent->drawTable_win(m_win->win);
                wrefresh(m_win->win);
        }

    };

    std::optional<gaeacomm::agentinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_info(src);
    if(_agent.has_value())
    {
        gaeacomm::agentinfo& agentinfo = _agent.value();
        std::vector<std::string> _item;

        _item.push_back(QString::number(src).toStdString());

        _item.push_back(QString::number(agentinfo.location.rt_target_lon_).toStdString());
        _item.push_back(QString::number(agentinfo.location.rt_target_lat_).toStdString());
        _item.push_back(QString::number(agentinfo.location.rt_target_hgt_).toStdString());
        _item.push_back(QString::number(agentinfo.location.rt_target_ref_).toStdString());
        _item.push_back(QString::number(agentinfo.location.rt_target_sim_timestamp).toStdString());
        _item.push_back(QString::number(agentinfo.location.speed).toStdString());
        _item.push_back(QString::number(agentinfo.location.roll).toStdString());
        _item.push_back(QString::number(agentinfo.location.pitch).toStdString());
        _item.push_back(QString::number(agentinfo.location.azimuth).toStdString());
        _item.push_back(agentinfo.location.bvalid_?"true":"false");

        _item.push_back(agentinfo.iffcode);


        QString modsig_infos;

        for(auto itor = agentinfo.modsig_infos.begin(); itor != agentinfo.modsig_infos.end(); itor++)
        {
            modsig_infos += QString("id:%1 val:%2\n").arg(itor->first).arg(QString::fromStdString(std::get<0>(itor->second)));
        }
        _item.push_back(modsig_infos.toStdString());

        QString modsig_field_infos;

        for(auto itor = agentinfo.modsig_field_infos.begin(); itor != agentinfo.modsig_field_infos.end(); itor++)
        {
            modsig_field_infos+= QString("id:%1 val:%2 n").arg(QString::fromStdString(itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.push_back(modsig_field_infos.toStdString());

//        _item.push_back(agentinfo.patterndata);

//        _item.push_back(agentinfo.agentdata);

//        _item.push_back(agentinfo.commstackconfig);

        if(!agentinfo.patterndata.empty())
        {
            _item.push_back("...");    
        }
        if(!agentinfo.agentdata.empty())
        {
            _item.push_back("...");    
        }
        if(!agentinfo.commstackconfig.empty())
        {
            _item.push_back("...");    
        }

        QString _childs;

        for(auto itor = agentinfo.m_childs.begin(); itor != agentinfo.m_childs.end(); itor++)
        {
            _childs+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.push_back(_childs.toStdString());


        QString _parents;

        for(auto itor = agentinfo.m_parents.begin(); itor != agentinfo.m_parents.end(); itor++)
        {
            _parents+= QString("id:%1 val:%2\n").arg((itor->first)).arg(QString::fromStdString(itor->second));
        }
        _item.push_back(_parents.toStdString());

        appenditem(src,std::move(_item));

    }
}

void MainWindow::update_simparams_slot()
{

    if(m_model_simparam)
    {
        std::vector<std::string> item;
        auto simparam_ = gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams();
        item.push_back(QString::number(simparam_.step_speed).toStdString());
        item.push_back(QString::number(simparam_.step_dt).toStdString());
        item.push_back(QString::number(simparam_.step_interval).toStdString());
        item.push_back(QString::number(simparam_.step_freq).toStdString());
        item.push_back(QString::number(simparam_.one_second_sim_step_second).toStdString());
        item.push_back(QString::number(simparam_.utc_timestamp_begin).toStdString());
        item.push_back(QString::number(simparam_.utc_timestamp_cur).toStdString());
        item.push_back(QString::number(simparam_.physics_timestamp).toStdString());
        item.push_back(QString::number(simparam_.sim_timestamp).toStdString());


        UINT32 rowCount = m_model_simparam->rowCount();
        if(rowCount == 0)
        {
            m_model_simparam->addRow_ex(std::move(item));
        }
        else
        {
            m_model_simparam->updateRow_ex(0, std::move(item));
        }
        if(m_show_table == 5)
        {
            clearTableWindow(m_win);
            m_model_simparam->drawTable_win(m_win->win);
            wrefresh(m_win->win);
        }
    }
}

void MainWindow::update_iffcode_slot(const std::string& src)
{

    auto appenditem=[&](const std::string &_key, std::vector<std::string>&& _item)
    {
        if(m_dataindex_iffcodes.find(_key) == m_dataindex_iffcodes.end())
        {
            UINT32 rowCount = m_model_iffcode->rowCount();
            m_model_iffcode->addRow_ex(std::move(_item));
            m_dataindex_iffcodes.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_iffcode->updateRow_ex(m_dataindex_iffcodes.at(_key), std::move(_item));
        }
        if(m_show_table == 6)
        {
            clearTableWindow(m_win);
            m_model_iffcode->drawTable_win(m_win->win);
            wrefresh(m_win->win);

        }
    };

    std::optional<gaeacomm::iffcodeinfo> _agent = gaeacomm::GaeaComm::getInstance().conn_channel().get_iffcodeinfo(src);
    if(_agent.has_value())
    {
        gaeacomm::iffcodeinfo& iffcodeinfo = _agent.value();
        std::vector<std::string> _item;

        _item.push_back(src);

        _item.push_back(QString::number(iffcodeinfo.fusion_id).toStdString());

        QString iff_agentss;

        for(auto itor = iffcodeinfo.iff_agents.begin(); itor != iffcodeinfo.iff_agents.end(); itor++)
        {
            iff_agentss += QString("id:%1 \n").arg(itor->first);
        }
        _item.push_back(iff_agentss.toStdString());

        appenditem(src,std::move(_item));
    }
}

void MainWindow::update_frametext_slot(const QString &agentIdSnd, const QString &agentIdRcv, const QString &cmmstkUsage, const QString &engineKeyedName, const QString &frameHexTxt, const QString &frameHexTxtori)
{
    if(m_model_frametext)
    {
        std::vector<std::string> _item;
        _item.reserve(6);
        _item.push_back(agentIdSnd.toStdString());
        _item.push_back(agentIdRcv.toStdString());
        _item.push_back(cmmstkUsage.toStdString());
        _item.push_back(engineKeyedName.toStdString());
        _item.push_back(frameHexTxt.toStdString());
        _item.push_back(frameHexTxtori.toStdString());
        FRAMETEXT_KEY_TYPE _key{agentIdSnd.toULongLong(),
                                agentIdRcv.toULongLong(),
                                cmmstkUsage.toStdString(),
                                engineKeyedName.toStdString()};
        if(m_dataindex_frametext.find(_key) == m_dataindex_frametext.end())
        {
            UINT32 rowCount = m_model_frametext->rowCount();
            m_model_frametext->addRow_ex(std::move(_item));
            m_dataindex_frametext.insert(std::make_pair(_key, rowCount));
        }
        else
        {
            m_model_frametext->updateRow_ex(m_dataindex_frametext.at(_key), std::move(_item));
        }

        if(m_show_table == 7)
        {
            clearTableWindow(m_win);
            m_model_frametext->drawTable_win(m_win->win);
            wrefresh(m_win->win);
        }
    }
}
#endif
