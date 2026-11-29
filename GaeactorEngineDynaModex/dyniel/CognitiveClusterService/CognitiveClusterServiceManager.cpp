#pragma execution_character_set("utf-8")
#include "CognitiveClusterServiceManager.h"


#include <QTimer>
#include "loghelper.h"

#include "AosKernelCommon.h"
#include "GengineCommon.h"
#include "src/OriginalDateTime.h"

#include "GaeaComm.h"
#include "SimParamEventDriver.h"
#include "CognitiveClusterFactory.h"
#include "easy/profiler.h"
#include "CognitiveBase.h"
#include "CognitiveIFFBase.h"
#include "CognitiveEMSigFeatureBase.h"
#include "CognitiveSWSigFeatureBase.h"
#include "CognitiveKnowledgeGraphBase.h"
#include "settingsconfig.h"
#include "redismanager.h"
#include "runningmodeconfig.h"

#include "./proto/protoc/ProcessTransInfo.pb.h"
namespace cognitiveclusterservice {
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
CognitiveClusterServiceManager & CognitiveClusterServiceManager::getInstance()
{
    static CognitiveClusterServiceManager cognitiveclusterservice;
    return cognitiveclusterservice;
}
#endif
CognitiveClusterServiceManager::CognitiveClusterServiceManager(QObject *parent)
    :QObject(parent)
    ,m_assess_iff_processor(nullptr)
    ,m_pStepEventDriver(nullptr)
{
    m_cognitiveclusterservice_id = gng::GengineCommon::generate_random_positive_uint64();

    m_publish_channel_cognitiveclusterservice_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COGNITIVECLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);


    m_subscribe_channel_agent_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR).c_str());

    m_subscribe_channel_agent_sensing_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR).c_str());

    m_publish_channel_agent_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_agent_changed_sync_data_index = 0;
    publish_agent_update_index(m_agent_changed_sync_data_index);

    m_publish_channel_agent_sensing_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_SENSING_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_agent_sensing_changed_sync_data_index = 0;
    publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);

    std::stringstream ss;
    ss<<"publish cognitiveclusterservice_sets_changed \n";
    ss<<"subscribe gaectorhub_agent_sensing_changed \n";
    ss<<"subscribe gaeactorhub_agent_changed \n";
    ss<<"subscribe gaector_process_status_changed \n";

    TRACE_LOG_PRINT_EX2(ss);

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&CognitiveClusterServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));


    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Changed_array>(m_subscribe_channel_agent_update_cluster,
                                                                                                                           std::bind(&CognitiveClusterServiceManager::deal_agent_changed_data_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array>(m_subscribe_channel_agent_sensing_update_cluster,
                                                                                                                                   std::bind(&CognitiveClusterServiceManager::deal_agent_sensing_changed_data_callback,
                                                                                                                                             this,
                                                                                                                                             std::placeholders::_1,
                                                                                                                                             std::placeholders::_2));
#endif

    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().cognitivecluster_threads : 1;
    std::cout<<" cognitivecluster_threads "<< usingThreads <<"\n";
    m_assess_iff_processor = new threadpoolutils::ThreadPoolProcessor<tagAssessIffItem>(" cognitive pool", usingThreads);
    m_assess_iff_processor->set_deal_event_func_callback(std::bind(&CognitiveClusterServiceManager::deal_assess_iff_event_callback, this,std::placeholders::_1));

}

void CognitiveClusterServiceManager::eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    eventutils::sync_simparam_event_driver_speed(m_pStepEventDriver);
    switch (eventtype) {
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER:
    {
        eventparam::event_param_ptr_obj* ptrigger_heart_beat = dynamic_cast<eventparam::event_param_ptr_obj*>(pParam);
        if(ptrigger_heart_beat && ptrigger_heart_beat->m_pObject)
        {
            if(ptrigger_heart_beat->m_pObject)
            {
                tagCognitivePluginInfo* p_tagCognitivePluginInfo = reinterpret_cast<tagCognitivePluginInfo*>(ptrigger_heart_beat->m_pObject);
                if(p_tagCognitivePluginInfo)
                {
                    if(!gaeacomm::GaeaComm::getInstance().conn_channel().is_agent_attached(p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid))
                    {
                        tagAssessIffItem _tagAssessIffItem{E_EVENT_PROCESS_TYPE_ASSESS_IFF,
                                                       ptrigger_heart_beat->m_e_event_plugin_type,
                                                       event_id,
                                                       ptrigger_heart_beat->m_pObject};

                        m_assess_iff_processor->appendEvent(std::move(_tagAssessIffItem));
                    }
                }
            }
        }
    }
    break;
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    {
        tagAssessIffItem _tagAssessIffItem{E_EVENT_PROCESS_TYPE_OODA_UPDATE,
                                       E_EVENT_PLUGIN_TYPE_UNKWON,
                                       0,
                                       nullptr};

        m_assess_iff_processor->appendEvent(std::move(_tagAssessIffItem));
    }break;
//#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    case E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS:
    {
        tagAssessIffItem _tagAssessIffItem{E_EVENT_PROCESS_TYPE_ECAL_PUBLISH,
                                       E_EVENT_PLUGIN_TYPE_UNKWON,
                                       0,
                                       nullptr};

        m_assess_iff_processor->appendEvent(std::move(_tagAssessIffItem));
    }
    break;
//#endif
    default:break;
    }
}

void CognitiveClusterServiceManager::deal_assess_iff_event_callback(const tagAssessIffItem &eventdata)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_ASSESS_IFF:
    {
        tagCognitivePluginInfo* p_tagCognitivePluginInfo = reinterpret_cast<tagCognitivePluginInfo*>(eventdata.m_pObject);
        if(p_tagCognitivePluginInfo)
        {
            QReadLocker _cognitiveplugineventdrivers_mutex_locker (&m_cognitiveplugineventdrivers_mutex);
            auto _cognitiveplugineventdrivers_itor = m_cognitiveplugineventdrivers.find(eventdata.m_event_id);
            if(_cognitiveplugineventdrivers_itor != m_cognitiveplugineventdrivers.end())
            {
                const tagCognitivePluginInfo *p_tagCognitivePluginInfo_event = _cognitiveplugineventdrivers_itor->second;

                if(p_tagCognitivePluginInfo &&
                    p_tagCognitivePluginInfo_event &&
                    p_tagCognitivePluginInfo_event == p_tagCognitivePluginInfo &&
                    p_tagCognitivePluginInfo->m_ptagCognitiveInfo &&
                    p_tagCognitivePluginInfo->m_pCognitivePluginBase)
                {
#ifdef USING_TRANS_BY_ECAL
                    
                    auto handing_infos = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_ids(p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid,
                                                                                                        p_tagCognitivePluginInfo->m_ptagCognitiveInfo->iffcode.toStdString());

                    std::list<uint64_t> &_modgsiglist = p_tagCognitivePluginInfo->m_ptagCognitiveInfo->m_modgsiglist;

//                    std::cout<<" event call back+++++++++++agentid: "<<p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid <<" plugin "<<p_tagCognitivePluginInfo->pluginName.toStdString()<<" "<<handing_infos.size()<<" \n";
                    switch (eventdata.e_event_plugin_type)
                    {
                    case E_EVENT_PLUGIN_TYPE_IFF:
                    {
                        cgntv::CognitiveIFFBase * pCognitiveIFFBase = dynamic_cast<cgntv::CognitiveIFFBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveIFFBase)
                        {
                            auto handing_infos_itor = handing_infos.begin();
                            while(handing_infos_itor != handing_infos.end())
                            {
                                const TARGETHANDING_KEY &target_fusion_id = handing_infos_itor->first;
                                QString target_fusion_id_str = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_fusion_id.target_index, target_fusion_id.fusion_id);
                                QStringList evidences_in_support;
                                QStringList evidences_against;
                                QStringList assumptions;
                                cgntv::CognitiveIFFResultType ret = pCognitiveIFFBase->assess_iff_result(p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid,
                                                                                                         target_fusion_id_str,
                                                                                                         evidences_in_support,
                                                                                                         evidences_against,
                                                                                                         assumptions);
                                if(ret != cgntv::CognitiveIFF_UNKNOWN)
                                {
                                    QString _hash_field_handling_agnt_ids_hase_location_key = QString("%1_%2_%3").arg(COGNITIVE_PLUGIN_STR).arg(p_tagCognitivePluginInfo->pluginName).arg(p_tagCognitivePluginInfo->pluginKey);
                                    QJsonObject valobj;
                                    valobj.insert("threatstatus",ret);
                                    QJsonArray resons;
                                    for(auto item:evidences_in_support)
                                    {
                                        resons.push_back(item);
                                    }
                                    valobj.insert("evidences_in_support",resons);

                                    QString val = aos::AosKernelCommon::json_object_to_string(valobj);
                                    gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingCognitivepluginStatus(target_fusion_id.target_index,
                                                                                                                                        target_fusion_id.fusion_id,
                                                                                                                                        _hash_field_handling_agnt_ids_hase_location_key.toStdString(),
                                                                                                                                        val.toStdString());
                                }
                                handing_infos_itor++;
                            }
                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_SWSIGF:
                    {
                        cgntv::CognitiveSWSigFeatureBase * pCognitiveSWSigFeatureBase = dynamic_cast<cgntv::CognitiveSWSigFeatureBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveSWSigFeatureBase)
                        {

                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_EMSIGF:
                    {
                        cgntv::CognitiveEMSigFeatureBase * pCognitiveEMSigFeatureBase = dynamic_cast<cgntv::CognitiveEMSigFeatureBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveEMSigFeatureBase)
                        {

                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_KG:
                    {

                    }
                    break;
                    default:
                        break;
                    }
#else

                    auto handing_infos = gaeacomm::ConnectionGraph::get_all_target_handling_id_location(p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid,
                                                                                                        p_tagCognitivePluginInfo->m_ptagCognitiveInfo->iffcode);

                    std::list<uint64_t> &_modgsiglist = p_tagCognitivePluginInfo->m_ptagCognitiveInfo->m_modgsiglist;

                    //            std::cout<<" event call back+++++++++++agentid: "<<p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid <<" plugin "<<p_tagCognitivePluginInfo->pluginName.toStdString()<<" \n";
                    switch (eventdata.e_event_plugin_type)
                    {
                    case E_EVENT_PLUGIN_TYPE_IFF:
                    {
                        cgntv::CognitiveIFFBase * pCognitiveIFFBase = dynamic_cast<cgntv::CognitiveIFFBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveIFFBase)
                        {
                            auto handing_infos_itor = handing_infos.begin();
                            while(handing_infos_itor != handing_infos.end())
                            {
                                const QString& target_fusion_id = handing_infos_itor->first;
                                QStringList evidences_in_support;
                                QStringList evidences_against;
                                QStringList assumptions;
                                cgntv::CognitiveIFFResultType ret = pCognitiveIFFBase->assess_iff_result(p_tagCognitivePluginInfo->m_ptagCognitiveInfo->agentid,
                                                                                                         target_fusion_id,
                                                                                                         evidences_in_support,
                                                                                                         evidences_against,
                                                                                                         assumptions);
                                if(ret != cgntv::CognitiveIFF_UNKNOWN)
                                {
                                    QString _hash_field_handling_agnt_ids_hase_location_key = QString("%1_%2_%3").arg(COGNITIVE_PLUGIN_STR).arg(p_tagCognitivePluginInfo->pluginName).arg(p_tagCognitivePluginInfo->pluginKey);
                                    QJsonObject valobj;
                                    valobj.insert("threatstatus",ret);
                                    QJsonArray resons;
                                    for(auto item:evidences_in_support)
                                    {
                                        resons.push_back(item);
                                    }
                                    valobj.insert("evidences_in_support",resons);

                                    QString val = aos::AosKernelCommon::json_object_to_string(valobj);
                                    RedisManager::getInstance().set_hash(target_fusion_id.toStdString(),
                                                                         _hash_field_handling_agnt_ids_hase_location_key.toStdString(),
                                                                         val.toStdString());
                                }
                                handing_infos_itor++;
                            }
                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_SWSIGF:
                    {
                        cgntv::CognitiveSWSigFeatureBase * pCognitiveSWSigFeatureBase = dynamic_cast<cgntv::CognitiveSWSigFeatureBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveSWSigFeatureBase)
                        {

                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_EMSIGF:
                    {
                        cgntv::CognitiveEMSigFeatureBase * pCognitiveEMSigFeatureBase = dynamic_cast<cgntv::CognitiveEMSigFeatureBase *>(p_tagCognitivePluginInfo->m_pCognitivePluginBase);
                        if(pCognitiveEMSigFeatureBase)
                        {

                        }
                    }
                    break;
                    case E_EVENT_PLUGIN_TYPE_KG:
                    {

                    }
                    break;
                    default:
                        break;
                    }
#endif
                }
            }
        }
    }break;
    case E_EVENT_PROCESS_TYPE_OODA_UPDATE:
    {
        gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();
    }
    break;
    case E_EVENT_PROCESS_TYPE_ECAL_PUBLISH:
    {
#ifdef USING_TRANS_BY_ECAL
        gaeacomm::GaeaComm::getInstance().conn_channel().trigger_publish_proto_array_channel(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH);
#endif
    }
    break;
    default:
        break;
    }

}

#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
void CognitiveClusterServiceManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto infotype = jsonobj.value("infotype").toString();
    auto status = jsonobj.value("status").toString();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR))
    {
//        std::cout<<"deal gaectorhub_agent_sensing_changed reset"<< std::endl;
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
                }
            }
            agent_reset();
        }
        if((infotype == "sensingmedia_update") && (status == "reset"))
        {
            agent_sensing_reset();
        }
    }
}

void CognitiveClusterServiceManager::publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_cognitiveclusterservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_update_cluster_recv, val.toStdString());
}

void CognitiveClusterServiceManager::publish_agent_sensing_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_cognitiveclusterservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_sensing_update_cluster_recv, val.toStdString());
}

#endif

void CognitiveClusterServiceManager::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
    ::msg::ProcessTransInfo::msg_Agent_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Changed_array *>(pdata);
    if(pmsg)
    {
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
        if(m_agent_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
#endif
        {
            m_agent_changed_sync_data_index = pmsg->publish_info().sync_pack_index();
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
            publish_agent_update_index(m_agent_changed_sync_data_index);
#endif
            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                QString val = QString::fromStdString(pmsg->array_elements(i));
                QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
                auto infotype = jsonobj.value("infotype").toString();
                auto status = jsonobj.value("status").toString();
//                std::cout<<"deal gaeactorhub_agent_changed \n";
                if(infotype == "agent_update" && (status == "running"))
                {
                    update_cognitive_plugins(jsonobj);
                }
            }
        }
    }
}

void CognitiveClusterServiceManager::deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata)
{

    ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *>(pdata);
    if(pmsg)
    {
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
        if(m_agent_sensing_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
#endif
        {
            m_agent_sensing_changed_sync_data_index = pmsg->publish_info().sync_pack_index();
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
            publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);
#endif
            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                QString val = QString::fromStdString(pmsg->array_elements(i));
                QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
                auto infotype = jsonobj.value("infotype").toString();
                auto status = jsonobj.value("status").toString();
//                std::cout<<"deal gaectorhub_agent_sensing_changed \n";
                if((infotype == "sensingmedia_update") && (status == "running"))
                {
                    update_cognitive_modsig_plugins(jsonobj);
                }
            }
        }
    }
}

void CognitiveClusterServiceManager::set_deal_data_send_callback(deal_sendata_callback _deal_sendata_callback)
{
    m_deal_sendata_callback = std::move(_deal_sendata_callback);
}

CognitiveClusterServiceManager::~CognitiveClusterServiceManager()
{
    deal_status_to_gaeactor_hub_manager(false);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_cognitiveclusterservice_sets_changed);
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_sensing_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_sensing_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);
#endif

    if(m_assess_iff_processor)
    {
        delete m_assess_iff_processor;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }
}

void CognitiveClusterServiceManager::init()
{
    m_pStepEventDriver = new eventutils::SimParamUVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&CognitiveClusterServiceManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

    m_pStepEventDriver->start();

    {
        TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        eventutils::tagEventInfo eventinfo_driveralive;
        eventinfo_driveralive.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_driveralive.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_driveralive.timeout = 1000;
        eventinfo_driveralive.bEnableAdjustSpeed = false;
        eventinfo_driveralive.bEnablePause = false;
        eventinfo_driveralive.repeattimes = 0;
        eventinfo_driveralive.peventpayload.m_eventtype = E_EVENT_TYPE_ID_EVENT_DRIVER_ALIVE;
        eventinfo_driveralive.peventpayload.m_itime = curtimestamp+1000;

        m_pStepEventDriver->addevent_run(std::move(eventinfo_driveralive));


        eventutils::tagEventInfo eventinfo_ooda_update;
        eventinfo_ooda_update.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_ooda_update.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_ooda_update.timeout = SettingsConfig::getInstance().ooda_update_period();
        eventinfo_ooda_update.bEnableAdjustSpeed = false;
        eventinfo_ooda_update.bEnablePause = false;
        eventinfo_ooda_update.repeattimes = 0;
        eventinfo_ooda_update.peventpayload.m_eventtype = E_EVENT_TYPE_ID_OODA_UPDATE;
        eventinfo_ooda_update.peventpayload.m_itime = curtimestamp+SettingsConfig::getInstance().ooda_update_period();

        m_pStepEventDriver->addevent_run(std::move(eventinfo_ooda_update));
//#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
#ifdef USING_TRANS_BY_ECAL
        eventutils::tagEventInfo eventinfo_ecal_publish_process;
        eventinfo_ecal_publish_process.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
        eventinfo_ecal_publish_process.m_eventId = gng::GengineCommon::generate_random_positive_uint64();
        eventinfo_ecal_publish_process.timeout = 100;
        eventinfo_ecal_publish_process.bEnableAdjustSpeed = false;
        eventinfo_ecal_publish_process.bEnablePause = false;
        eventinfo_ecal_publish_process.repeattimes = 0;
        eventinfo_ecal_publish_process.peventpayload.m_eventtype = E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS;
        eventinfo_ecal_publish_process.peventpayload.m_itime = curtimestamp+SettingsConfig::getInstance().ooda_update_period();

        m_pStepEventDriver->addevent_run(std::move(eventinfo_ecal_publish_process));
#endif
//#endif

    }

}

void CognitiveClusterServiceManager::run()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
}

void CognitiveClusterServiceManager::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype","cognitiveclusterservice_update");
    jsonobj.insert("operatetype",bStatus);
    jsonobj.insert("cognitiveclusterserviceid",get_redis_cognitiveclusterservice_key());
    jsonobj.insert("cognitiveclusterids",QJsonArray());
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_cognitiveclusterservice_sets(),get_redis_cognitiveclusterservice_channel().toStdString(),val.toStdString());
    }
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_cognitiveclusterservice_sets_changed, val.toStdString());
}



QString CognitiveClusterServiceManager::get_redis_cognitiveclusterservice_key()
{
    return QString::number(m_cognitiveclusterservice_id);
}

QString CognitiveClusterServiceManager::get_redis_cognitiveclusterservice_channel()
{
    return "cognitiveclusterservice_"+QString::fromStdString(SettingsConfig::getInstance().getHostName())+"_"+get_redis_cognitiveclusterservice_key();
}

bool CognitiveClusterServiceManager::update_cognitive_plugins(const QJsonObject &initjson)
{
    auto operatetype = initjson.value("operatetype").toBool();
    auto infotype = initjson.value("infotype").toString();
    auto agentid = initjson.value("agentid").toString();
    auto agentkey = initjson.value("agentkey").toString();
    auto patternsig = initjson.value("patternsig").toString();

    auto useIb = initjson.value("useIb").toBool();
    bool ret = false;
    if(useIb)
    {
        if(operatetype)
        {
            auto cognitiveConfig = initjson.value("cognitiveConfig").toObject();
            auto iffcode = initjson.value("iffcode").toString();
            auto clusterCodes = initjson.value("clusterCodes").toArray();

            QStringList _clusterCodes;
            for(auto item:clusterCodes)
            {
                _clusterCodes.append(item.toString());
            }

//            if(!cognitiveConfig.isEmpty())
//            {
//                qDebug()<<" add Cognitive plugin-----------------------------------agentid: "<<agentid <<" agent count "<<m_cognitiveplugins.size() <<" "<<cognitiveConfig<<"\n";
//            }
            ret = append_cognitive_plugins(agentid.toULongLong(),
                                           std::move(cognitiveConfig),
                                           std::move(iffcode),
                                           std::move(_clusterCodes));
        }
        else
        {
            ret = remove_cognitive_plugins(agentid.toULongLong());
        }
    }
    return ret;
}


bool CognitiveClusterServiceManager::append_cognitive_plugins(const uint64_t &agentid,
                                                            QJsonObject &&cognitiveConfig,
                                                            QString&& iffcode,
                                                            QStringList&& _clusterCodes)
{
    bool bret = false;
    QWriteLocker locker(&m_cognitiveplugins_mutex);

    if(m_cognitiveplugins.find(agentid) == m_cognitiveplugins.end())
    {        
        auto plugins = cognitiveConfig.value("plugins").toArray();

        tagCognitiveInfo _tagCognitiveInfo;
        _tagCognitiveInfo.agentid = agentid;
        _tagCognitiveInfo.cognitiveConfig = std::move(cognitiveConfig);
        _tagCognitiveInfo.iffcode = std::move(iffcode);
        _tagCognitiveInfo._clusterCodes = std::move(_clusterCodes);
//        _tagCognitiveInfo.m_cognitivePlugins.reserve(plugins.size());

        if(plugins.empty())
        {
            return bret;
        }
        m_cognitiveplugins.insert(std::make_pair(agentid, std::move(_tagCognitiveInfo)));

//        std::cout<<" add Cognitive plugin+++++++++++agentid: "<<agentid <<" agent count "<<m_cognitiveplugins.size()<<"\n";

        tagCognitiveInfo &_tagCognitiveInfo_tmp = m_cognitiveplugins[agentid];

        _tagCognitiveInfo_tmp.m_cognitivePlugins.resize(plugins.size());
        for(int index = 0; index < plugins.size(); index++)
        {
            tagCognitivePluginInfo &_tagCognitivePluginInfo = _tagCognitiveInfo_tmp.m_cognitivePlugins[index];
            _tagCognitivePluginInfo.m_ptagCognitiveInfo = &_tagCognitiveInfo_tmp;

            auto pluginitemobj = plugins.at(index).toObject();
            _tagCognitivePluginInfo.pluginKey = pluginitemobj.value("pluginKey").toString();
            _tagCognitivePluginInfo.pluginName = pluginitemobj.value("pluginName").toString();
            _tagCognitivePluginInfo.cgntvKeyword = pluginitemobj.value("cgntvKeyword").toString();
            _tagCognitivePluginInfo.runningInterval = pluginitemobj.value("runningInterval").toInt();

            _tagCognitivePluginInfo.bValid = true;
            QString str = _tagCognitivePluginInfo.pluginName;
            QString extracted = str.left(str.indexOf("_"));
            E_EVENT_PLUGIN_TYPE _event_plugin_type = E_EVENT_PLUGIN_TYPE_UNKWON;

            if(extracted == "cgntviff")
            {
                _tagCognitivePluginInfo.m_pCognitivePluginBase = cgntv::CognitiveClusterFactory::build_cognitive_iff_or_null(_tagCognitivePluginInfo.pluginName);
                _event_plugin_type = E_EVENT_PLUGIN_TYPE_IFF;
                _tagCognitivePluginInfo.m_pCognitivePluginBase->set_deal_data_send_callback(m_deal_sendata_callback);
            }
            else if(extracted == "cgntvswsigf")
            {
                //TO DO
                _tagCognitivePluginInfo.m_pCognitivePluginBase = nullptr;
                _event_plugin_type = E_EVENT_PLUGIN_TYPE_SWSIGF;
            }
            else if(extracted == "cgntvemsigf")
            {
                _tagCognitivePluginInfo.m_pCognitivePluginBase = cgntv::CognitiveClusterFactory::build_cognitive_emsigf_or_null(_tagCognitivePluginInfo.pluginName);
                _tagCognitivePluginInfo.m_pCognitivePluginBase->set_deal_data_send_callback(m_deal_sendata_callback);
                _event_plugin_type = E_EVENT_PLUGIN_TYPE_EMSIGF;

            }
            else if(extracted == "cgntvkg_")
            {
                //TO DO
                _tagCognitivePluginInfo.m_pCognitivePluginBase = nullptr;
                _event_plugin_type = E_EVENT_PLUGIN_TYPE_KG;
            }
            else
            {
                _tagCognitivePluginInfo.bValid = false;
                continue;
            }
            if(_tagCognitivePluginInfo.m_pCognitivePluginBase)
            {
                _tagCognitivePluginInfo.m_pCognitivePluginBase->set_cgntvKeyword(_tagCognitivePluginInfo.cgntvKeyword);
                _tagCognitivePluginInfo.m_pCognitivePluginBase->initialize();
            }
            _tagCognitivePluginInfo.m_eventid = gng::GengineCommon::generate_random_positive_uint64();

            tagCognitivePluginInfo *p_tagCognitiveInfo = &_tagCognitivePluginInfo;
            if(p_tagCognitiveInfo &&  p_tagCognitiveInfo->m_pCognitivePluginBase)
            {
                QWriteLocker _cognitiveplugineventdrivers_mutex_locker (&m_cognitiveplugineventdrivers_mutex);
                m_cognitiveplugineventdrivers.insert(std::make_pair(p_tagCognitiveInfo->m_eventid, p_tagCognitiveInfo));
//                std::cout<<" add Cognitive plugin+++++++++++agentid: "<<agentid <<" plugin name "<<p_tagCognitiveInfo->pluginName.toStdString()<<" plugins count "<<p_tagCognitiveInfo->m_ptagCognitiveInfo->m_cognitivePlugins.size()<<"\n";
            }

            if(_tagCognitivePluginInfo.bValid)
            {
                eventutils::tagEventInfo eventinfo2;
                eventinfo2.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
                eventinfo2.m_eventId = _tagCognitivePluginInfo.m_eventid;
                eventinfo2.timeout = p_tagCognitiveInfo->runningInterval;
                eventinfo2.bEnableAdjustSpeed = false;
                eventinfo2.bEnablePause = false;
                eventinfo2.repeattimes = 0;
                eventinfo2.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER;
                TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                eventinfo2.peventpayload.m_itime = curtimestamp + p_tagCognitiveInfo->runningInterval;

                eventparam::event_param_ptr_obj *ptirgger_runtimej = new eventparam::event_param_ptr_obj(p_tagCognitiveInfo,_event_plugin_type);
                if(ptirgger_runtimej)
                {
                    eventinfo2.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
                }
                m_pStepEventDriver->addevent_run(std::move(eventinfo2));

            }
        }
        if(m_cognitiveplugins[agentid].m_cognitivePlugins.empty())
        {
            auto _m_cognitiveplugins_itor = m_cognitiveplugins.find(agentid);
            if(_m_cognitiveplugins_itor != m_cognitiveplugins.end())
            {
                m_cognitiveplugins.erase(_m_cognitiveplugins_itor);
                bret = false;
            }
        }
        bret = true;
    }
    return bret;
}

bool CognitiveClusterServiceManager::remove_cognitive_plugins(const uint64_t &agentid)
{
    QWriteLocker locker(&m_cognitiveplugins_mutex);
    auto itor = m_cognitiveplugins.find(agentid);
    if(itor != m_cognitiveplugins.end())
    {
        tagCognitiveInfo &_tagCognitiveInfo = itor->second;

        auto & _cognitivePlugins = _tagCognitiveInfo.m_cognitivePlugins;

        for(auto _cognitivePluginitem:_cognitivePlugins)
        {
            if(_cognitivePluginitem.m_pCognitivePluginBase)
            {
                m_pStepEventDriver->stop_clearevent(_cognitivePluginitem.m_eventid);

                {
                    QWriteLocker _cognitiveplugineventdrivers_mutex_locker (&m_cognitiveplugineventdrivers_mutex);
                    auto _cognitiveplugineventdrivers_itor = m_cognitiveplugineventdrivers.find(_cognitivePluginitem.m_eventid);
                    if(_cognitiveplugineventdrivers_itor != m_cognitiveplugineventdrivers.end())
                    {
                        m_cognitiveplugineventdrivers.erase(_cognitiveplugineventdrivers_itor);
                    }
                }
                _cognitivePluginitem.m_pCognitivePluginBase->deleteLater();
            }
        }
        m_cognitiveplugins.erase(itor);
        return true;
    }
    return false;
}

bool CognitiveClusterServiceManager::update_cognitive_modsig_plugins(const QJsonObject &initjson)
{
    auto operatetype = initjson.value("operatetype").toBool();
    auto infotype = initjson.value("infotype").toString();
    auto agentid = initjson.value("agentid").toString();
    QString modsigid = initjson.value("modsigid").toString();

    bool ret = false;
    if(operatetype)
    {
        ret = append_cognitive_agent_modsig_plugins(agentid.toULongLong(),
                                       modsigid.toULongLong());
    }
    else
    {
        ret = remove_cognitive_agent_modsig_plugins(agentid.toULongLong(), modsigid.toULongLong());
    }


    return ret;
}

bool CognitiveClusterServiceManager::append_cognitive_agent_modsig_plugins(const uint64_t &agentid, const uint64_t &modsigid)
{
    QWriteLocker locker(&m_cognitiveplugins_mutex);
    if(m_cognitiveplugins.find(agentid) != m_cognitiveplugins.end())
    {
        tagCognitiveInfo _tagCognitiveInfo = m_cognitiveplugins.at(agentid);
        auto _exist_itor = std::find_if(_tagCognitiveInfo.m_modgsiglist.begin(),
                                        _tagCognitiveInfo.m_modgsiglist.end(),[&modsigid](const std::list<uint64_t>::value_type &vt)
                                        {
                                            return vt == modsigid;
                                        });
        if(_exist_itor == _tagCognitiveInfo.m_modgsiglist.end())
        {
            _tagCognitiveInfo.m_modgsiglist.push_back(modsigid);
//            std::cout<<" add Cognitive plugin+++++++++++agentid: "<<agentid <<"modsigid"<<modsigid<<" plugins count "<<_tagCognitiveInfo.m_modgsiglist.size()<<std::endl;
            return true;
        }
    }
    return false;
}

bool CognitiveClusterServiceManager::remove_cognitive_agent_modsig_plugins(const uint64_t &agentid, const uint64_t &modsigid)
{
    QWriteLocker locker(&m_cognitiveplugins_mutex);
    if(m_cognitiveplugins.find(agentid) != m_cognitiveplugins.end())
    {
        tagCognitiveInfo _tagCognitiveInfo = m_cognitiveplugins.at(agentid);
        auto _exist_itor = std::find_if(_tagCognitiveInfo.m_modgsiglist.begin(),
                                        _tagCognitiveInfo.m_modgsiglist.end(),[&modsigid](const std::list<uint64_t>::value_type &vt)
                                        {
                                            return vt == modsigid;
                                        });
        if(_exist_itor != _tagCognitiveInfo.m_modgsiglist.end())
        {
            _tagCognitiveInfo.m_modgsiglist.erase(_exist_itor);
            return true;
        }
    }
    return false;
}

void CognitiveClusterServiceManager::agent_reset()
{
    QWriteLocker locker(&m_cognitiveplugins_mutex);

    auto _cognitivecoreplugins_itor = m_cognitiveplugins.begin();
    while(_cognitivecoreplugins_itor != m_cognitiveplugins.end())
    {
        tagCognitiveInfo &_tagCognitiveInfo = _cognitivecoreplugins_itor->second;

        auto & _cognitivePlugins = _tagCognitiveInfo.m_cognitivePlugins;

        for(auto _cognitivePluginitem:_cognitivePlugins)
        {
            if(_cognitivePluginitem.m_pCognitivePluginBase)
            {
                m_pStepEventDriver->stop_clearevent(_cognitivePluginitem.m_eventid);
                {
                    QWriteLocker _cognitiveplugineventdrivers_mutex_locker (&m_cognitiveplugineventdrivers_mutex);
                    auto _cognitiveplugineventdrivers_itor = m_cognitiveplugineventdrivers.find(_cognitivePluginitem.m_eventid);
                    if(_cognitiveplugineventdrivers_itor != m_cognitiveplugineventdrivers.end())
                    {
                        m_cognitiveplugineventdrivers.erase(_cognitiveplugineventdrivers_itor);
                    }
                }
                _cognitivePluginitem.m_pCognitivePluginBase->deleteLater();
            }
        }
        _cognitivecoreplugins_itor++;
    }

    m_cognitiveplugins.clear();
    deal_status_to_gaeactor_hub_manager(true);
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
#endif
    gaeacomm::ConnectionRedis::getInstance().reset_ooda_update_frames();
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    m_agent_changed_sync_data_index = 0;
    publish_agent_update_index(m_agent_changed_sync_data_index);
#endif


    std::cout<<"reset---------------------------------\n";
}

void CognitiveClusterServiceManager::agent_sensing_reset()
{
    QWriteLocker locker(&m_cognitiveplugins_mutex);
    auto _cognitivecoreplugins_itor = m_cognitiveplugins.begin();
    while(_cognitivecoreplugins_itor != m_cognitiveplugins.end())
    {
        tagCognitiveInfo &_tagCognitiveInfo = _cognitivecoreplugins_itor->second;
        _tagCognitiveInfo.m_modgsiglist.clear();
        _cognitivecoreplugins_itor++;
    }

#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    m_agent_sensing_changed_sync_data_index = 0;
    publish_agent_sensing_update_index(m_agent_sensing_changed_sync_data_index);
#endif
    std::cout<<"reset---------------------------------agent sensing\n";
}
}
