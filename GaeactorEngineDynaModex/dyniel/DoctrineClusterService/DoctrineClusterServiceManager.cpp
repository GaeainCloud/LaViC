#pragma execution_character_set("utf-8")
#include "DoctrineClusterServiceManager.h"
#include "eventdriver.h"

#include <QTimer>
#include "loghelper.h"

#include "AosKernelCommon.h"
#include "GaeaComm.h"
#include "SimParamEventDriver.h"
#include "src/OriginalDateTime.h"

#include "ConnectionGraph.h"
#include "CognitiveClusterFactory.h"
#include "easy/profiler.h"
#include "CognitiveBase.h"
#include "CognitiveIFFBase.h"
#include "CognitiveEMSigFeatureBase.h"
#include "CognitiveSWSigFeatureBase.h"
#include "CognitiveKnowledgeGraphBase.h"
#include "settingsconfig.h"
#include "redismanager.h"
#include "httpclientinstance.h"
#include "GengineCommon.h"
#include "runningmodeconfig.h"


#include "./proto/protoc/ProcessTransInfo.pb.h"

#define AGENT_CHECK_INTERVAL  1000
namespace doctrineclusterservice {

#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
DoctrineClusterServiceManager & DoctrineClusterServiceManager::getInstance()
{
    static DoctrineClusterServiceManager doctrineclusterservice;
    return doctrineclusterservice;
}
#endif
DoctrineClusterServiceManager::DoctrineClusterServiceManager(QObject *parent)
    :QObject(parent)
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
    ,m_exec_cmd_callback(nullptr)
#endif
    ,m_doctrinecluster_processor(nullptr)
    ,m_pStepEventDriver(nullptr)
{
    m_doctrineclusterservice_id = gng::GengineCommon::generate_random_positive_uint64();

    m_publish_channel_doctrineclusterservice_sets_changed = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_DOCTRINECLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
    m_subscribe_process_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_subscribe_channel_agent_update_cluster = gaeactorcomm::GaeactorComm::getInstance().allocProtobufSubscribeTopicChannel<::msg::ProcessTransInfo::msg_Agent_Changed_array>(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR).c_str());

    m_publish_channel_agent_update_cluster_recv = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR)+"_subscribe").c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_agent_changed_sync_data_index = 0;
    publish_agent_update_index(m_agent_changed_sync_data_index);

    std::stringstream ss;
    ss<<"publish doctrineclusterservice_sets_changed \n";
    ss<<"subscribe gaectorhub_agent_sensing_changed \n";
    ss<<"subscribe gaeactorhub_agent_changed \n";
    ss<<"subscribe gaector_process_status_changed \n";

    TRACE_LOG_PRINT_EX2(ss);

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_process_status,std::bind(&DoctrineClusterServiceManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));

    gaeactorcomm::GaeactorComm::getInstance().set_protobuf_data_callback<::msg::ProcessTransInfo::msg_Agent_Changed_array>(m_subscribe_channel_agent_update_cluster,
                                                                                                                           std::bind(&DoctrineClusterServiceManager::deal_agent_changed_data_callback,
                                                                                                                                     this,
                                                                                                                                     std::placeholders::_1,
                                                                                                                                     std::placeholders::_2));
#endif
    UINT32 usingThreads = runningmode::RunningModeConfig::getInstance().get_MODE_USING_AGENT_ACTION_UPDATE_PARALLEL() ? SettingsConfig::getInstance().advanced_cfg().doctrinecluster_threads : 1;

    std::cout<<" doctrinecluster_threads "<< usingThreads <<"\n";
    m_doctrinecluster_processor = new threadpoolutils::ThreadPoolProcessor<tagDdoctrineItem>(" doctrinecluster_processor ",usingThreads);
    m_doctrinecluster_processor->set_deal_event_func_callback(std::bind(&DoctrineClusterServiceManager::deal_doctrine_event_callback, this,std::placeholders::_1));


}

void DoctrineClusterServiceManager::eventdriver_callback(eventparam::event_param_base* pParam, const UINT64 &event_id, const E_EVENT_TYPE_ID &eventtype)
{
    eventutils::sync_simparam_event_driver_speed(m_pStepEventDriver);
    switch (eventtype) {
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER:
    {
        eventparam::event_param_ptr_obj* ptrigger_heart_beat = dynamic_cast<eventparam::event_param_ptr_obj*>(pParam);
        if(ptrigger_heart_beat && ptrigger_heart_beat->m_pObject)
        {
#ifdef USING_CONCURRENT_HASH_MAP

            const tagDdoctrinesInfo * ptagDdoctrinesInfo = nullptr;
            {
                tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::const_accessor _doctrinesconfigs_const_accessor;
                if(m_doctrinesconfigs.find(_doctrinesconfigs_const_accessor, ptrigger_heart_beat->m_agentid))
                {
                    ptagDdoctrinesInfo = &_doctrinesconfigs_const_accessor->second;
                }
            }
            if(ptagDdoctrinesInfo && ptagDdoctrinesInfo->isNeedTriggerAction())
            {
                tagDdoctrineItem _tagDdoctrineItem{E_EVENT_PROCESS_TYPE_DOCTRINE,
                                                   ptrigger_heart_beat->m_e_event_plugin_type,
                                                   ptrigger_heart_beat->m_agentid,
                                                   event_id,
                                                   ptrigger_heart_beat->m_pObject,
                                                   "",
                                                   "",
                                                   "",
                                                   0,
                                                   QJsonArray()};

                m_doctrinecluster_processor->appendEvent(std::move(_tagDdoctrineItem));
            }
#else
            QReadLocker locker(&m_doctrinesconfigs_mutex);
            auto _doctrinesconfigs_itor = m_doctrinesconfigs.find(ptrigger_heart_beat->m_agentid);
            if(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
            {
                if(_doctrinesconfigs_itor->second.isNeedTriggerAction())
                {
                    tagDdoctrineItem _tagDdoctrineItem{E_EVENT_PROCESS_TYPE_DOCTRINE,
                                                       ptrigger_heart_beat->m_e_event_plugin_type,
                                                       ptrigger_heart_beat->m_agentid,
                                                       event_id,
                                                       ptrigger_heart_beat->m_pObject,
                                                       "",
                                                       "",
                                                       "",
                                                       0,
                                                       QJsonArray()};

                    m_doctrinecluster_processor->appendEvent(std::move(_tagDdoctrineItem));
                }
            }
#endif

        }
    }
    break;
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER_GENERATE_ACTION:
    {
        eventparam::event_param_trigger_action_ptr_obj* ptrigger_heart_beat = dynamic_cast<eventparam::event_param_trigger_action_ptr_obj*>(pParam);
        if(ptrigger_heart_beat && ptrigger_heart_beat->m_pObject)
        {
            tagDdoctrineItem _tagDdoctrineItem{E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_ACTION,
                                               ptrigger_heart_beat->m_e_event_plugin_type,
                                               ptrigger_heart_beat->m_agentid,
                                               event_id,
                                               ptrigger_heart_beat->m_pObject,
                                               ptrigger_heart_beat->m_agent_iffcode,
                                               ptrigger_heart_beat->m_handing_id_key,
                                               ptrigger_heart_beat->m_doctSignature,
                                               ptrigger_heart_beat->m_action_index,
                                               QJsonArray()};

            m_doctrinecluster_processor->appendEvent(std::move(_tagDdoctrineItem));
        }
    }
    break;
    case E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEALSEND_ACTION:
    {
        eventparam::event_param_trigger_dealsend_action* ptrigger_heart_beat = dynamic_cast<eventparam::event_param_trigger_dealsend_action*>(pParam);
        if(ptrigger_heart_beat)
        {
            tagDdoctrineItem _tagDdoctrineItem{E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_DEALSEND_ACTION,
                                               E_EVENT_PLUGIN_TYPE_AGENT_TRIGGER_DEALSEND_ACTION,
                                               ptrigger_heart_beat->m_agentid,
                                               event_id,
                                               nullptr,
                                               ptrigger_heart_beat->m_agent_iffcode,
                                               ptrigger_heart_beat->m_handing_id_key,
                                               ptrigger_heart_beat->m_doctSignature,
                                               ptrigger_heart_beat->m_action_index,
                                               std::move(ptrigger_heart_beat->m_cmds)};

            m_doctrinecluster_processor->appendEvent(std::move(_tagDdoctrineItem));
        }
    }
    break;
    case E_EVENT_TYPE_ID_OODA_UPDATE:
    {
        tagDdoctrineItem _tagDdoctrineItem{E_EVENT_PROCESS_TYPE_OODA_UPDATE,
                                           E_EVENT_PLUGIN_TYPE_UNKWON,
                                           0,
                                           event_id,
                                           nullptr,
                                           "",
                                           "",
                                           "",
                                           0,
                                           QJsonArray()};
    }
    break;
    default:break;
    }
}


void DoctrineClusterServiceManager::deal_doctrine_event_callback(const tagDdoctrineItem &eventdata)
{
    switch (eventdata.m_process_type) {
    case E_EVENT_PROCESS_TYPE_DOCTRINE:
    {
#ifdef USING_CONCURRENT_HASH_MAP
        tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::accessor _doctrinesconfigs_const_accessor;
        if(m_doctrinesconfigs.find(_doctrinesconfigs_const_accessor, eventdata.m_agent_id))
        {
            if(_doctrinesconfigs_const_accessor->second.isNeedTriggerAction())
            {
                deal_agent_status_check(_doctrinesconfigs_const_accessor->second);
            }
        }
#else
        }
        QReadLocker locker(&m_doctrinesconfigs_mutex);
        auto _doctrinesconfigs_itor = m_doctrinesconfigs.find(eventdata.m_agent_id);
        if(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
        {
            if(_doctrinesconfigs_itor->second.isNeedTriggerAction())
            {
                deal_agent_status_check(_doctrinesconfigs_itor->second);
            }
        }
#endif
    }break;
    case E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_ACTION:
    {
        const UINT64  &_agent_id = eventdata.m_agent_id;
        const QString &_agent_iffcode = eventdata.m_agent_iffcode;
        const QString &_handing_id_key = eventdata.m_handing_id_key;
        const QString &_doctSignature = eventdata.m_doctSignature;
        const UINT64 &_action_index = eventdata.m_action_index;

#ifdef USING_CONCURRENT_HASH_MAP

        const tagDdoctrinesInfo * ptagDdoctrinesInfo = nullptr;
        {
            tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::const_accessor _doctrinesconfigs_const_accessor;
            if(m_doctrinesconfigs.find(_doctrinesconfigs_const_accessor, eventdata.m_agent_id))
            {
                ptagDdoctrinesInfo = &_doctrinesconfigs_const_accessor->second;
            }
        }
        if(ptagDdoctrinesInfo)
        {
            const std::unordered_map<QString, tagDoctrinesItemInfo> &_doctrineitems = ptagDdoctrinesInfo->m_doctrineitems;
            auto _doctrineitems_itor = _doctrineitems.find(eventdata.m_doctSignature);
            if(_doctrineitems_itor != _doctrineitems.end())
            {
                if(_action_index >= 0 && _action_index < _doctrineitems_itor->second.doctActions.size())
                {
                    const tagDdoctrinesItemActionInfo& p_tagCognitivePluginInfo  = _doctrineitems_itor->second.doctActions[_action_index];
                    deal_agent_trigger_action(_agent_id, _agent_iffcode, _handing_id_key, eventdata.m_doctSignature,_action_index, p_tagCognitivePluginInfo);
                }
            }
        }
#else

        QReadLocker locker(&m_doctrinesconfigs_mutex);
#if 0
        const tagDdoctrinesItemActionInfo* p_tagCognitivePluginInfo = reinterpret_cast<const tagDdoctrinesItemActionInfo*>(eventdata.m_pObject);
        if(p_tagCognitivePluginInfo)
        {
            deal_agent_trigger_action(_agent_id, _agent_iffcode, _handing_id_key, *p_tagCognitivePluginInfo);
        }
#else
        auto _doctrinesconfigs_itor = m_doctrinesconfigs.find(eventdata.m_agent_id);
        if(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
        {
            std::unordered_map<QString, tagDoctrinesItemInfo> &_doctrineitems = _doctrinesconfigs_itor->second.m_doctrineitems;
            auto _doctrineitems_itor = _doctrineitems.find(eventdata.m_doctSignature);
            if(_doctrineitems_itor != _doctrineitems.end())
            {
                if(_action_index >= 0 && _action_index < _doctrineitems_itor->second.doctActions.size())
                {
                    const tagDdoctrinesItemActionInfo p_tagCognitivePluginInfo  = _doctrineitems_itor->second.doctActions[_action_index];
                    locker.unlock(); // Release lock before heavy processing
                    deal_agent_trigger_action(_agent_id, _agent_iffcode, _handing_id_key, eventdata.m_doctSignature,_action_index, p_tagCognitivePluginInfo);
                }
            }
        }
#endif
#endif
    }
    break;
    case E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_DEALSEND_ACTION:
    {
        UINT64 itimeout = 0;
        {
            QMutexLocker locker(&m_register_trigger_action_event_ids_mutex);
            auto itor = m_register_trigger_action_event_ids.find(eventdata.m_event_id);
            if(itor != m_register_trigger_action_event_ids.end())
            {
                itimeout = itor->second;
                m_register_trigger_action_event_ids.erase(itor);
            }
        }
        for(auto item : eventdata.m_cmds)
        {
            qDebug()<<" trigger action delay "<<itimeout<<" ms "<<item;
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
            auto jsonstr = aos::AosKernelCommon::json_object_to_string(item.toObject());
            if(m_exec_cmd_callback)
            {
                m_exec_cmd_callback(jsonstr);
            }
#else
            if (!HttpClientInstance::getInstance().execute_poicmd(item.toObject()))
            {
                std::cout << "http error" << std::endl;
            }
#endif
        }
    }
    break;
    case E_EVENT_PROCESS_TYPE_OODA_UPDATE:
    {
        gaeacomm::ConnectionRedis::getInstance().update_ooda_trigger();
    }
    break;
    default:
        break;
    }
}

void DoctrineClusterServiceManager::deal_agent_status_check(tagDdoctrinesInfo & ptagDdoctrinesInfo)
{
    UINT64 agent_id = ptagDdoctrinesInfo.agentid;
    QString agent_iffcode = ptagDdoctrinesInfo.iffcode;

#ifdef USING_TRANS_BY_ECAL
    
    auto target_handling_cognitiveplugin = gaeacomm::GaeaComm::getInstance().conn_channel().get_all_target_handling_cognitiveplugin_by_agentdetect(agent_id, agent_iffcode.toStdString());
    if(target_handling_cognitiveplugin.empty())
    {
        tagDoctTargetPlugins handing_plugintyperesult;
        deal_agent_register_action(agent_id, agent_iffcode, "null", handing_plugintyperesult, ptagDdoctrinesInfo);
    }
    else
    {
        auto target_handling_cognitiveplugin_itor = target_handling_cognitiveplugin.cbegin();
        while (target_handling_cognitiveplugin_itor != target_handling_cognitiveplugin.cend())
        {
            auto target_handing_id_pair = target_handling_cognitiveplugin_itor->first;
            QString handing_id_key = gaeacomm::ConnectionRedis::get_tgtfsn_id_key(target_handing_id_pair.target_index, target_handing_id_pair.fusion_id);
            const std::list<std::tuple<std::string, std::string>> & cognitiveplugins = target_handling_cognitiveplugin_itor->second;


            tagDoctTargetPlugins handing_plugintyperesult;
            for(auto cognitiveplugins_itor = cognitiveplugins.cbegin(); cognitiveplugins_itor != cognitiveplugins.cend(); cognitiveplugins_itor++)
            {
                const std::tuple<std::string, std::string>& cognitiveplugins_item = *cognitiveplugins_itor;

                QString field_cognitive_plugin_keyword = QString::fromStdString(std::get<0>(cognitiveplugins_item));
                QString field_cognitive_plugin_val = QString::fromStdString(std::get<1>(cognitiveplugins_item));
                parse_cognitive_plugin_info(handing_id_key, field_cognitive_plugin_keyword, field_cognitive_plugin_val, handing_plugintyperesult);
            }

            /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
            deal_agent_register_action(agent_id, agent_iffcode, handing_id_key, handing_plugintyperesult, ptagDdoctrinesInfo);

            target_handling_cognitiveplugin_itor++;
        }
    }
#else

    QString fusion_id_str = "*";
    std::optional<std::string> fusion_id = gaeacomm::ConnectionRedis::get_iffcode_fusion_id(gaeacomm::ConnectionRedis::get_iffcode_head_key(agent_iffcode));
    if(fusion_id.has_value())
    {
        fusion_id_str = QString::fromStdString(fusion_id.value());
    }

    QString detect_handing_id_key_head = QString(AGENTDETECT_STR) +"_";
    //redis存储的targetid 为 trt_id_xxxxxxx【targetid】_xxxxxxx【sensorcluster id】_xxxxxxx【sensoid】_xxxxxxx【iffcode】
    QString target_patternkey = detect_handing_id_key_head + gaeacomm::ConnectionRedis::get_tgtfsn_id_() + "*_"+QString("%1").arg(fusion_id_str);

    std::unordered_map<QString,std::string> modsig_hashmap_val;
    modsig_hashmap_val = RedisManager::getInstance().get_hscan_match_key(gaeacomm::ConnectionRedis::get_agent_hash_head_key(agent_id).toStdString() ,
                                                                         target_patternkey.toStdString());

    if(modsig_hashmap_val.empty())
    {
        tagDoctTargetPlugins handing_plugintyperesult;
        deal_agent_register_action(agent_id, agent_iffcode, "", handing_plugintyperesult, ptagDdoctrinesInfo);
    }
    else
    {
        for(auto modsigitor = modsig_hashmap_val.begin(); modsigitor != modsig_hashmap_val.end(); modsigitor++)
        {
            if(modsigitor->second == VAL_VALID)
            {
                QString detect_handing_id_key = modsigitor->first;
                QString handing_id_key = detect_handing_id_key.mid(detect_handing_id_key_head.size(), detect_handing_id_key.size() - detect_handing_id_key_head.size());

                tagDoctTargetPlugins handing_plugintyperesult;
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                //处理一个 handing 的 cognitive plugin 处理的状态
                std::unordered_map<QString,std::string> handleIds_hashmap_val;
                RedisManager::getInstance().get_hash_map(handing_id_key.toStdString(), handleIds_hashmap_val);


                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                //                auto handleIds_hashmap_val_itor = handleIds_hashmap_val.find(PLACEHOLDER_STR);
                //                if(handleIds_hashmap_val_itor != handleIds_hashmap_val.end())
                //                {
                //                    if(fusion_id_str.toStdString() == handleIds_hashmap_val_itor->second)
                //                    {
                //                        continue;
                //                    }
                //                }
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                for(auto modsigitor = handleIds_hashmap_val.begin(); modsigitor != handleIds_hashmap_val.end(); modsigitor++)
                {
                    if(!modsigitor->first.isEmpty())
                    {
                        if(modsigitor->first.startsWith(COGNITIVE_PLUGIN_STR))
                        {
                            parse_cognitive_plugin_info(handing_id_key, modsigitor->first, QString::fromStdString(modsigitor->second), handing_plugintyperesult);
                        }
                    }
                }
                /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                deal_agent_register_action(agent_id, agent_iffcode, handing_id_key, handing_plugintyperesult, ptagDdoctrinesInfo);
            }
        }
    }
#endif

}

void DoctrineClusterServiceManager::parse_cognitive_plugin_info(const QString& handing_id_key,
                                                                const QString &field_cognitive_plugin_keyword,
                                                                const QString &field_cognitive_plugin_val,
                                                                tagDoctTargetPlugins &handing_plugintyperesult)
{
    QString detect_agent_id_head = QString("%1_").arg(COGNITIVE_PLUGIN_STR);
    QString pluginname = field_cognitive_plugin_keyword.mid(detect_agent_id_head.size(), field_cognitive_plugin_keyword.size() - detect_agent_id_head.size());
    QString pluginType = pluginname.split("_").at(0);
    QJsonObject detect_assesse_item = aos::AosKernelCommon::string_to_json_object(field_cognitive_plugin_val);
//    std::cout<<" handing "<<handing_id_key.toStdString()<<
//        " plugin "<<pluginname.toStdString()<<
//        " pluginType "<<pluginType.toStdString()<<
//        " reaseon "<<detect_assesse_item.value("threatstatus").toArray().at(0).toString().toStdString()<<
//        " threatstatus "<<detect_assesse_item.value("threatstatus").toInt()<<"\n";

    if(handing_plugintyperesult.plugin_match_conditions.find(pluginType) != handing_plugintyperesult.plugin_match_conditions.end())
    {
        std::unordered_set<QString> & resultlist = handing_plugintyperesult.plugin_match_conditions.at(pluginType);
        if(pluginType == TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF)
        {
            if(detect_assesse_item.value("threatstatus").toInt() == -1)
            {
                resultlist.insert("NO THREAT");
            }
            else if(detect_assesse_item.value("threatstatus").toInt() == 1)
            {
                resultlist.insert("THREAT");
            }
        }
        else if(pluginType == TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF)
        {
            if(detect_assesse_item.value("threatstatus").toInt() == -1)
            {
                resultlist.insert("NO THREAT");
            }
            else if(detect_assesse_item.value("threatstatus").toInt() == 1)
            {
                resultlist.insert("THREAT");
            }
        }
        else if(pluginType == TARGET_PLUGIN_KEYWORD_CGNTVIFF)
        {
            if(detect_assesse_item.value("threatstatus").toInt() == -1)
            {
                resultlist.insert("NO THREAT");
            }
            else if(detect_assesse_item.value("threatstatus").toInt() == 1)
            {
                resultlist.insert("THREAT");
            }
        }
        else if(pluginType == TARGET_PLUGIN_KEYWORD_CGNTVKG)
        {
            if(detect_assesse_item.value("threatstatus").toInt() == -1)
            {
                resultlist.insert("NO THREAT");
            }
            else if(detect_assesse_item.value("threatstatus").toInt() == 1)
            {
                resultlist.insert("THREAT");
            }
        }
    }
}

void DoctrineClusterServiceManager::deal_agent_register_action(const UINT64& agent_id,
                                                               const QString& agent_iffcode,
                                                               const QString& handing_id_key,
                                                               const tagDoctTargetPlugins &handing_plugintyperesult,
                                                               tagDdoctrinesInfo &ptagDdoctrinesInfo)
{
    auto _doctrineitems_itor = std::find_if(ptagDdoctrinesInfo.m_doctrineitems.begin(),
                                            ptagDdoctrinesInfo.m_doctrineitems.end(),[&handing_plugintyperesult](const std::unordered_map<QString, tagDoctrinesItemInfo>::value_type &vt){
                                                return vt.second.bvalid && vt.second.isNeedTriggerAction() && vt.second.doctTargetPlugins.ismatach(handing_plugintyperesult);
                                            });
    if(_doctrineitems_itor != ptagDdoctrinesInfo.m_doctrineitems.end())
    {
        const QString & doctSignature = _doctrineitems_itor->first;
        std::vector<tagDdoctrinesItemActionInfo>& _doctActions = _doctrineitems_itor->second.doctActions;

        for(int i = 0; i < _doctActions.size(); i++)
        {
            tagDdoctrinesItemActionInfo& _tagDdoctrinesItemActionInfo = _doctActions[i];

            if(_tagDdoctrinesItemActionInfo.m_bTrigger)
            {
                continue;
            }
            if(!_tagDdoctrinesItemActionInfo.m_brepeatPeriod)
            {
                _tagDdoctrinesItemActionInfo.m_bTrigger = true;
            }
//

//            std::cout<<"--------------------------------------------------------------\n";
//            std::cout<<"agent_id "<<agent_id<<
//                " agent_iffcode "<<agent_iffcode.toStdString()<<
//                " handing_id_key "<<handing_id_key.toStdString()<<
//                " runningInterval "<<_tagDdoctrinesItemActionInfo.runningInterval<<
//                " timestamp "<<stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()<<"\n";

//            auto printfval=[](const QString& title, const std::vector<QString> & vec)
//            {
//                std::cout<<"title "<<title.toStdString();
//                for(int i = 0; i < vec.size(); i++)
//                {
//                    std::cout<<" "<<vec[i].toStdString();
//                }
//                std::cout<<" \n";
//            };

//            {
//                printfval("handlingAgentFileters",          _tagDdoctrinesItemActionInfo.handlingAgentFileters);
//                printfval("handlingAgentSelector",          _tagDdoctrinesItemActionInfo.handlingAgentSelector);
//                for(int j = 0; j < _tagDdoctrinesItemActionInfo.handlingAgentActions.size(); j++)
//                {
//                    std::cout<<" "<<_tagDdoctrinesItemActionInfo.handlingAgentActions[j].subject.toStdString()<<
//                    " "<<_tagDdoctrinesItemActionInfo.handlingAgentActions[j].keyword.toStdString()<<
//                    " "<<_tagDdoctrinesItemActionInfo.handlingAgentActions[j].timeOffset<<
//                        " "<<_tagDdoctrinesItemActionInfo.handlingAgentActions[j].inputVar.toStdString()<<"\n";
//                }
//            }

            UINT64 _eventId = gng::GengineCommon::generate_random_positive_uint64();
            if(_tagDdoctrinesItemActionInfo.handing_id_key_eventid.find(handing_id_key) == _tagDdoctrinesItemActionInfo.handing_id_key_eventid.end())
            {
                _tagDdoctrinesItemActionInfo.handing_id_key_eventid.insert(std::make_pair(handing_id_key, _eventId));
            }
            else
            {
                _eventId = _tagDdoctrinesItemActionInfo.handing_id_key_eventid.at(handing_id_key);
            }


            int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
            QString targethandingid_val = handing_id_key.mid(tgtfsn_id_size, handing_id_key.size() - tgtfsn_id_size);
            auto targethandinglist = targethandingid_val.split("_");
            bool isAllocFollowagent_NeedSkip = false;
//            UINT32 iAllocFollowagents_max = 1;
//            if(targethandinglist.size() == 2)
//            {
//                std::optional<std::unordered_map<UINT64, bool>> followagents = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_followagent(targethandinglist.at(0).toULongLong(),
//                                                                                                                                                                targethandinglist.at(1).toULongLong());
//                if(followagents.has_value() && !followagents.value().empty() && followagents.value().size() >=  iAllocFollowagents_max)
//                {
//                    isAllocFollowagent_NeedSkip = true;
//                }
//            }
            if(isAllocFollowagent_NeedSkip)
            {
                return;
            }
//            std::cout<<handing_id_key.toStdString() <<" +++++check \n";

            eventutils::tagEventInfo eventinfo;
            eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
            eventinfo.m_eventId = _eventId;
            eventinfo.timeout = _tagDdoctrinesItemActionInfo.runningInterval;
            eventinfo.bEnableAdjustSpeed = false;
            eventinfo.bEnablePause = false;
            eventinfo.repeattimes = 0;
            eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER_GENERATE_ACTION;
            TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            eventinfo.peventpayload.m_itime = curtimestamp + _tagDdoctrinesItemActionInfo.runningInterval;

            eventparam::event_param_trigger_action_ptr_obj *ptirgger_runtimej = new eventparam::event_param_trigger_action_ptr_obj(agent_id,
                                                                                                                                   doctSignature,
                                                                                                                                   i,
                                                                                                                                   agent_iffcode,
                                                                                                                                   handing_id_key,
                                                                                                                                   (void*)&_tagDdoctrinesItemActionInfo,
                                                                                                                                   E_EVENT_PLUGIN_TYPE_AGENT_TRIGGER_ACTION);
            if(ptirgger_runtimej)
            {
                eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
            }
            m_pStepEventDriver->addevent_run(std::move(eventinfo));
        }
    }
}

void DoctrineClusterServiceManager::deal_agent_trigger_action(const UINT64 &_agent_id,
                                                              const QString &_agent_iffcode,
                                                              const QString &_handing_id_key,
                                                              const QString& _doctSignature,
                                                              const UINT64& _action_index,
                                                              const tagDdoctrinesItemActionInfo &ptagDdoctrinesInfo)
{
//    std::cout<<"**********************************************************\n";
//    std::cout<<"agent_id "<<_agent_id<<
//        " agent_iffcode "<<_agent_iffcode.toStdString()<<
//        " handing_id_key "<<_handing_id_key.toStdString()<<
//        " runningInterval "<<ptagDdoctrinesInfo.runningInterval<<
//        " timestamp "<<stdutils::OriDateTime::getCurrentUTCTimeStampMSecs()<<"\n";


//    auto printfval=[](const QString& title, const std::vector<QString> & vec)
//    {
//        std::cout<<"title "<<title.toStdString();
//        for(int i = 0; i < vec.size(); i++)
//        {
//            std::cout<<" "<<vec[i].toStdString();
//        }
//        std::cout<<" \n";
//    };

//    printfval("handlingAgentFileters",          ptagDdoctrinesInfo.handlingAgentFileters);
//    printfval("handlingAgentSelector",          ptagDdoctrinesInfo.handlingAgentSelector);
//    for(int j = 0; j < ptagDdoctrinesInfo.handlingAgentActions.size(); j++)
//    {
//        std::cout<<" "<<ptagDdoctrinesInfo.handlingAgentActions[j].subject.toStdString()<<
//            " "<<ptagDdoctrinesInfo.handlingAgentActions[j].keyword.toStdString()<<
//            " "<<ptagDdoctrinesInfo.handlingAgentActions[j].timeOffset<<
//            " "<<ptagDdoctrinesInfo.handlingAgentActions[j].inputVar.toStdString()<<"\n";
//    }


    auto generate_cmds=[&]()->std::unordered_map<UINT64, QJsonArray>
    {
        std::unordered_map<UINT64, QJsonArray> cmds;
        if(!ptagDdoctrinesInfo.handlingAgentFileters.empty() &&
            !ptagDdoctrinesInfo.handlingAgentSelector.empty() &&
            !ptagDdoctrinesInfo.handlingAgentActions.empty())
        {
            const QString &AgentFileter = ptagDdoctrinesInfo.handlingAgentFileters[0];
            const QString &AgentSelector = ptagDdoctrinesInfo.handlingAgentSelector[0];

            UINT64 childagentid = 0;
            int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
            QString targethandingid_val = _handing_id_key.mid(tgtfsn_id_size, _handing_id_key.size() - tgtfsn_id_size);
            auto targethandinglist = targethandingid_val.split("_");
            bool isAllocFollowagent_NeedSkip = false;
//            UINT32 iAllocFollowagents_max = 2;
//            if(targethandinglist.size() == 2)
//            {
//                std::optional<std::unordered_map<UINT64, bool>> followagents = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_followagent(targethandinglist.at(0).toULongLong(),
//                                                                                                                                                              targethandinglist.at(1).toULongLong());
//                if(followagents.has_value() && !followagents.value().empty() && followagents.value().size() >=  iAllocFollowagents_max)
//                {
//                    isAllocFollowagent_NeedSkip = true;
//                }
//            }
//            std::cout<<_handing_id_key.toStdString() <<" check \n";


            {
                QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                if(m_agent_followagent_using.find(_agent_id) == m_agent_followagent_using.end())
                {
                    m_agent_followagent_using.insert(std::pair(_agent_id, std::unordered_map<UINT64, QString>()));

                }
            }


            if(!isAllocFollowagent_NeedSkip)
            {
                if(AgentSelector == "RandomAvailableSelect")
                {
#ifdef USING_TRANS_BY_ECAL
                    auto agentlist = gaeacomm::GaeaComm::getInstance().conn_channel().getAttachChildAgentids(_agent_id, false, false);
#else
                    auto agentlist = gaeacomm::ConnectionRedis::getAttachChildAgentids(_agent_id, false, false);
#endif
                    if(agentlist.empty())
                    {

#ifdef USING_TRANS_BY_ECAL
                        agentlist= gaeacomm::GaeaComm::getInstance().conn_channel().getCollaborateAgentids(_agent_id);
#else
                        agentlist = gaeacomm::ConnectionRedis::getCollaborateAgentids(_agent_id);
#endif
                        auto agentlist_itor = std::find_if(agentlist.begin(),
                                                           agentlist.end(),[&](const std::list<std::tuple<UINT64,gaeacomm::E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                               UINT64 targetId = std::get<0>(vt);
                                                               auto agent_relationship = std::get<1>(vt);
                                                               if((agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH) ||
                                                                   (agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH))
                                                               {
                                                                   return false;
                                                               }
                                                               {
                                                                   QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                                                                   if(m_agent_followagent_using.at(_agent_id).find(targetId) != m_agent_followagent_using.at(_agent_id).end())
                                                                   {
                                                                       return false;
                                                                   }
                                                               }
                                                               return targetId == _agent_id;
                                                           });
                        if(agentlist_itor != agentlist.end())
                        {
                            agentlist.erase(agentlist_itor);
                        }
                    }
                    if(!agentlist.empty())
                    {
                        auto agentlist_itor2 = std::find_if(agentlist.begin(),
                                                            agentlist.end(),[&](const std::list<std::tuple<UINT64,gaeacomm::E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                                UINT64 targetId = std::get<0>(vt);
                                                                auto agent_relationship = std::get<1>(vt);
                                                                if((agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH) ||
                                                                    (agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH))
                                                                {
                                                                    return false;
                                                                }
                                                                {
                                                                    QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                                                                    if(m_agent_followagent_using.at(_agent_id).find(targetId) != m_agent_followagent_using.at(_agent_id).end())
                                                                    {
                                                                        return false;
                                                                    }
                                                                }

#ifdef USING_TRANS_BY_ECAL
                                                                auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(targetId);
                                                                if(patternAgentsitemobj_val.has_value())
                                                                {
                                                                    QJsonObject patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
                                                                    QString agentLabel = patternAgentsitemobj.value("agentLabel").toString();
                                                                    if(AgentFileter == agentLabel)
                                                                    {
                                                                        return true;
                                                                    }
                                                                }
                                                                return false;
#else
                                std::string agent_bid_pattern_str;
                                if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_attach_hash_head_key(targetId).toStdString(), PLACEHOLDER_PATTERN_FIELD_STR, agent_bid_pattern_str))
                                {
                                    auto patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(agent_bid_pattern_str));
                                    QString agentLabel = patternAgentsitemobj.value("agentLabel").toString();
                                    if(AgentFileter == agentLabel)
                                    {
                                        return true;
                                    }
                                }
                                return false;
#endif
                                                            });
                        if(agentlist_itor2 != agentlist.end())
                        {
                            childagentid = std::get<0>(*agentlist_itor2);
                            stdutils::OriDateTime::sleep(1);
//                            std::cout <<" Child -------------------------------- select agent id "<<childagentid<<"\n";
                        }
                        else
                        {
                            auto Collaborateagentlist= gaeacomm::GaeaComm::getInstance().conn_channel().getCollaborateAgentids(_agent_id);
                            auto Collaborateagentlist_itor = std::find_if(Collaborateagentlist.begin(),
                                                               Collaborateagentlist.end(),[&](const std::list<std::tuple<UINT64,gaeacomm::E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                                   UINT64 targetId = std::get<0>(vt);
                                                                   auto agent_relationship = std::get<1>(vt);
                                                                   if((agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH) ||
                                                                       (agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH))
                                                                   {
                                                                       return false;
                                                                   }
                                                                   {
                                                                       QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                                                                       if(m_agent_followagent_using.at(_agent_id).find(targetId) != m_agent_followagent_using.at(_agent_id).end())
                                                                       {
                                                                           return false;
                                                                       }
                                                                   }
                                                                   return targetId == _agent_id;
                                                               });
                            if(Collaborateagentlist_itor != Collaborateagentlist.end())
                            {
                                Collaborateagentlist.erase(Collaborateagentlist_itor);
                            }
                            if(!Collaborateagentlist.empty())
                            {
                                auto Collaborateagentlist_itor2 = std::find_if(Collaborateagentlist.begin(),
                                                                    Collaborateagentlist.end(),[&](const std::list<std::tuple<UINT64,gaeacomm::E_AGENT_RELATIONSHIP>>::value_type &vt){
                                                                        UINT64 targetId = std::get<0>(vt);
                                                                        auto agent_relationship = std::get<1>(vt);
                                                                        if((agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_PARENT_DETACH) ||
                                                                            (agent_relationship == gaeacomm::E_AGENT_RELATIONSHIP_CHILD_DETACH))
                                                                        {
                                                                            return false;
                                                                        }
                                                                        {
                                                                            QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                                                                            if(m_agent_followagent_using.at(_agent_id).find(targetId) != m_agent_followagent_using.at(_agent_id).end())
                                                                            {
                                                                                return false;
                                                                            }
                                                                        }
                                                                        auto patternAgentsitemobj_val = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_patterndata(targetId);
                                                                        if(patternAgentsitemobj_val.has_value())
                                                                        {
                                                                            QJsonObject patternAgentsitemobj = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(patternAgentsitemobj_val.value()));
                                                                            QString agentLabel = patternAgentsitemobj.value("agentLabel").toString();
                                                                            if(AgentFileter == agentLabel)
                                                                            {
                                                                                return true;
                                                                            }
                                                                        }
                                                                        return false;

                                                                    });
                                if(Collaborateagentlist_itor2 != Collaborateagentlist.end())
                                {
                                    childagentid = std::get<0>(*Collaborateagentlist_itor2);
                                    stdutils::OriDateTime::sleep(1);
//                                    std::cout <<" Collaborate -------------------------------- select agent id "<<childagentid<<"\n";
                                }
                            }
                        }
                    }
                }

            }

            auto build_cmd=[&](const QString& subject,
                                 const QString& keyword,
                                 const UINT64& timeOffset,
                                 const QString& inputVar){


                QString subject_final = subject;
                subject_final = subject_final.replace("$$Self", QString::number(_agent_id));
                subject_final = subject_final.replace("$$SelectedAgentId", QString::number(childagentid));
                QString axnVars_final = inputVar;
                axnVars_final = axnVars_final.replace("$$TargetFusionId", _handing_id_key);
                axnVars_final = axnVars_final.replace("$$SelectedAgentId",QString::number(childagentid));

                if(axnVars_final.contains("$$TargetFusionLocation_lon") &&
                    axnVars_final.contains("$$TargetFusionLocation_lat") &&
                    axnVars_final.contains("$$TargetFusionLocation_hgt") &&
                    axnVars_final.contains("$$TargetFusionLocation_ref") &&
                    axnVars_final.contains("$$TargetFusionLocation_simtime"))
                {
                    //                    int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
                    //                    QString targethandingid_val = _handing_id_key.mid(tgtfsn_id_size, _handing_id_key.size() - tgtfsn_id_size);
                    //                    auto targethandinglist = targethandingid_val.split("_");
                    if(targethandinglist.size() == 2)
                    {
                        std::optional<gaeacomm::LocationInformationBase> _location = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_id_location(targethandinglist.at(0).toULongLong(),
                                                                                                                                                                      targethandinglist.at(1).toULongLong());
                        if(_location.has_value())
                        {
                            axnVars_final = axnVars_final.replace("$$TargetFusionLocation_lon",QString::number(_location.value().rt_target_lon_));
                            axnVars_final = axnVars_final.replace("$$TargetFusionLocation_lat",QString::number(_location.value().rt_target_lat_));
                            axnVars_final = axnVars_final.replace("$$TargetFusionLocation_hgt",QString::number(_location.value().rt_target_hgt_));
                            axnVars_final = axnVars_final.replace("$$TargetFusionLocation_ref",QString::number(_location.value().rt_target_ref_));
                            axnVars_final = axnVars_final.replace("$$TargetFusionLocation_simtime",QString::number(_location.value().rt_target_sim_timestamp));
                        }

                    }
                }


                QJsonObject jsobj;
                jsobj.insert("agentId", subject_final);
                QJsonArray parameters;

                QJsonObject parameteritem;
                parameteritem.insert("axnKeyword", keyword);
                QJsonArray axnVars;
                axnVars.push_back(axnVars_final);
                parameteritem.insert("axnVars", axnVars);
                parameters.push_back(parameteritem);
                jsobj.insert("parameters", parameters);

                auto cmds_itor = cmds.find(timeOffset);
                if(cmds_itor != cmds.end())
                {
                    QJsonArray &_cmds = cmds_itor->second;
                    _cmds.push_back(jsobj);
                }
                else
                {
                    QJsonArray _cmds;
                    _cmds.push_back(jsobj);
                    cmds.insert(std::make_pair(timeOffset, std::move(_cmds)));
                }
            };


            bool bDeal = true;

            for(int m = 0; m < ptagDdoctrinesInfo.handlingAgentActions.size(); m++)
            {
                const taghandlingAgentActions &_taghandlingAgentActions = ptagDdoctrinesInfo.handlingAgentActions.at(m);

                const QString& subject = _taghandlingAgentActions.subject;
                const QString& inputVar = _taghandlingAgentActions.inputVar;
//                qDebug()<<" subject "<<subject <<" inputVar "<<inputVar;
                if(subject.contains("$$SelectedAgentId") || inputVar.contains("$$SelectedAgentId"))
                {
                    if(childagentid != 0)
                    {
                        QMutexLocker _targethanding_followagent_using_mutexlocker(&m_targethanding_followagent_using_mutex);
                        auto _targethanding_followagent_using_itor =  m_targethanding_followagent_using.find(targethandingid_val);
                        if(_targethanding_followagent_using_itor == m_targethanding_followagent_using.end())
                        {
                            QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                            if(m_agent_followagent_using.at(_agent_id).find(childagentid) == m_agent_followagent_using.at(_agent_id).end())
                            {
                                m_agent_followagent_using.at(_agent_id).insert(std::make_pair(childagentid, _handing_id_key));
                                std::set<UINT64> followagentids;
                                followagentids.insert(childagentid);
                                m_targethanding_followagent_using.insert(std::make_pair(targethandingid_val, std::move(followagentids)));
                                std::cout<<"targethanding <<"<<targethandingid_val.toStdString()<<"+++++++++ first tracking by "<< childagentid <<" \n";
                                break;
                            }
                            else
                            {
                                bDeal = false;
//                                std::cout<<"targethanding <<"<<targethandingid_val.toStdString()<<"------- has been tracking by "<< childagentid <<" \n";
                            }
                        }
                        else
                        {
                            std::set<UINT64> &followagentids = _targethanding_followagent_using_itor->second;
                            if(followagentids.find(childagentid) != followagentids.end())
                            {
                                bDeal = false;
                            }
                            else
                            {
                                int maxsize = 1;
                                auto inputVartmp = inputVar;
                                if(inputVartmp.contains("$$TargetFusionLocation_lon") &&
                                    inputVartmp.contains("$$TargetFusionLocation_lat") &&
                                    inputVartmp.contains("$$TargetFusionLocation_hgt") &&
                                    inputVartmp.contains("$$TargetFusionLocation_ref") &&
                                    inputVartmp.contains("$$TargetFusionLocation_simtime"))
                                {
                                    inputVartmp = inputVartmp.replace("$$TargetFusionLocation_lon","0.0");
                                    inputVartmp = inputVartmp.replace("$$TargetFusionLocation_lat","0.0");
                                    inputVartmp = inputVartmp.replace("$$TargetFusionLocation_hgt","0.0");
                                    inputVartmp = inputVartmp.replace("$$TargetFusionLocation_ref","0.0");
                                    inputVartmp = inputVartmp.replace("$$TargetFusionLocation_simtime","0.0");
                                }

                                auto inputVarjs = aos::AosKernelCommon::string_to_json_object(inputVartmp);
                                if(inputVarjs.contains("maxFollowSize"))
                                {
                                    maxsize = inputVarjs.value("maxFollowSize").toInt(1);
                                }
                                if(followagentids.size() < maxsize)
                                {
                                    followagentids.insert(childagentid);
                                    QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
                                    if(m_agent_followagent_using.at(_agent_id).find(childagentid) == m_agent_followagent_using.at(_agent_id).end())
                                    {
                                        m_agent_followagent_using.at(_agent_id).insert(std::make_pair(childagentid, _handing_id_key));
                                    }
                                    bDeal = true;
                                    break;
                                }
                                else
                                {
                                    bDeal = false;
                                }

                            }
//                            std::cout<<"targethanding <<"<<targethandingid_val.toStdString()<<"------- has been tracking by "<< childagentid <<" \n";
                        }
//                        break;
                    }
                }
            }


            for(int j = 0; j < ptagDdoctrinesInfo.handlingAgentActions.size(); j++)
            {
                const taghandlingAgentActions &_taghandlingAgentActions = ptagDdoctrinesInfo.handlingAgentActions.at(j);


                const QString& subject = _taghandlingAgentActions.subject;
                const QString& keyword = _taghandlingAgentActions.keyword;
                const UINT64& timeOffset = _taghandlingAgentActions.timeOffset;
                const QString& inputVar = _taghandlingAgentActions.inputVar;

                if(subject.contains("$$SelectedAgentId") || inputVar.contains("$$SelectedAgentId"))
                {
                    if(childagentid != 0 && bDeal)
                    {
                        build_cmd(subject, keyword, timeOffset, inputVar);
                    }
                }
                else
                {
                    build_cmd(subject, keyword, timeOffset, inputVar);
                }
            }
        }
        return cmds;
    };


    auto cmds = generate_cmds();
    if(!cmds.empty())
    {
        auto itor = cmds.begin();
        while(itor != cmds.end())
        {
            UINT64 timeout = itor->first;
            QJsonArray &array = itor->second;

            if(timeout == 0)
            {
                for(auto item:array)
                {
                    qDebug()<<" trigger action immediately "<<item.toObject();
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
                    auto jsonstr = aos::AosKernelCommon::json_object_to_string(item.toObject());
                    if(m_exec_cmd_callback)
                    {
                        m_exec_cmd_callback(jsonstr);
                    }

#else
                    if (!HttpClientInstance::getInstance().execute_poicmd(item.toObject()))
                    {
                        std::cout << "http error" << std::endl;
                    }
#endif
                }
            }
            else
            {
                UINT64 _eventid = gng::GengineCommon::generate_random_positive_uint64();
                {
                    QMutexLocker locker(&m_register_trigger_action_event_ids_mutex);
                    m_register_trigger_action_event_ids.insert(std::make_pair(_eventid, timeout));
                }
                eventutils::tagEventInfo eventinfo;
                eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_ONCE;
                eventinfo.m_eventId = _eventid;
                eventinfo.timeout = timeout;
                eventinfo.bEnableAdjustSpeed = false;
                eventinfo.bEnablePause = false;
                eventinfo.repeattimes = 0;
                eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEALSEND_ACTION;
                TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
                eventinfo.peventpayload.m_itime = curtimestamp + timeout;

                eventparam::event_param_trigger_dealsend_action *ptirgger_runtimej = new eventparam::event_param_trigger_dealsend_action(_agent_id,
                                                                                                                                         _doctSignature,
                                                                                                                                         _action_index,
                                                                                                                                         _agent_iffcode,
                                                                                                                                         _handing_id_key,
                                                                                                                                         std::move(array));
                if(ptirgger_runtimej)
                {
                    eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
                }
                m_pStepEventDriver->addevent_run(std::move(eventinfo));
            }
            itor++;
        }
    }
}
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
void DoctrineClusterServiceManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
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
    }
}

void DoctrineClusterServiceManager::publish_agent_update_index(const UINT64 &_agent_changed_sync_data_index)
{
    QJsonObject jsonobj;
    jsonobj.insert("src",QString::fromStdString(gaeacomm::ConnectionRedis::get_doctrineclusterservice_sets()+"_subscribe"));
    jsonobj.insert("index",(INT32)_agent_changed_sync_data_index);
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_agent_update_cluster_recv, val.toStdString());
}
#else
void DoctrineClusterServiceManager::set_exec_cmd_callback(exec_cmd_callback _exec_cmd_callback)
{
    m_exec_cmd_callback = std::move(_exec_cmd_callback);
}

#endif
void DoctrineClusterServiceManager::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
    ::msg::ProcessTransInfo::msg_Agent_Changed_array *pmsg = const_cast<::msg::ProcessTransInfo::msg_Agent_Changed_array *>(pdata);
    if(pmsg)
    {
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
        if(m_agent_changed_sync_data_index != pmsg->publish_info().sync_pack_index())
#endif
        {
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
            m_agent_changed_sync_data_index = pmsg->publish_info().sync_pack_index();

            publish_agent_update_index(m_agent_changed_sync_data_index);
#endif
            for(int i = 0; i < pmsg->array_elements_size(); i++)
            {
                rapidjson::Document doc;
                doc.Parse(pmsg->array_elements(i).c_str());
                QString infotype = doc["infotype"].GetString();
                QString status = doc["status"].GetString();
//                std::cout<<"deal gaeactorhub_agent_changed"<< std::endl;
                if(infotype == "agent_update" && (status == "running"))
                {
                    update_doctrine_plugins(doc);
                }
            }
        }
    }
}

DoctrineClusterServiceManager::~DoctrineClusterServiceManager()
{
    deal_status_to_gaeactor_hub_manager(false);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_doctrineclusterservice_sets_changed);
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_channel_agent_update_cluster);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_channel_agent_update_cluster_recv);
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_subscribe_process_status);
#endif

    if(m_doctrinecluster_processor)
    {
        delete m_doctrinecluster_processor;
    }

    if(m_pStepEventDriver)
    {
        delete m_pStepEventDriver;
    }
}

void DoctrineClusterServiceManager::init()
{
    m_pStepEventDriver = new eventutils::SimParamUVEventDriver(this);
    m_pStepEventDriver->set_event_callback(std::bind(&DoctrineClusterServiceManager::eventdriver_callback,this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));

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
    }
}

void DoctrineClusterServiceManager::run()
{
    m_pStepEventDriver->setRunning_status(eventutils::E_RUNNING_STATUS_TYPE_START);
}

void DoctrineClusterServiceManager::deal_status_to_gaeactor_hub_manager(bool bStatus)
{
    QJsonObject jsonobj;
    jsonobj.insert("infotype","doctrineclusterservice_update");
    jsonobj.insert("operatetype",bStatus);
    jsonobj.insert("doctrineclusterserviceid",get_redis_doctrineclusterservice_key());
    jsonobj.insert("doctrineclusterids",QJsonArray());
    QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);
    if(!runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_doctrineclusterservice_sets(),get_redis_doctrineclusterservice_channel().toStdString(),val.toStdString());
    }
    gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_channel_doctrineclusterservice_sets_changed, val.toStdString());
}



QString DoctrineClusterServiceManager::get_redis_doctrineclusterservice_key()
{
    return QString::number(m_doctrineclusterservice_id);
}

QString DoctrineClusterServiceManager::get_redis_doctrineclusterservice_channel()
{
    return "doctrineclusterservice_"+QString::fromStdString(SettingsConfig::getInstance().getHostName())+"_"+get_redis_doctrineclusterservice_key();
}

bool DoctrineClusterServiceManager::update_doctrine_plugins(const rapidjson::Document &doc)
{
    bool ret = false;
    auto operatetype = doc["operatetype"].GetBool();
    auto infotype =  doc["infotype"].GetString();
    auto agentid =  QString(doc["agentid"].GetString()).toULongLong();
    auto agentkey =  doc["agentkey"].GetString();
    auto patternsig =  doc["patternsig"].GetString();

    if(operatetype)
    {
        const rapidjson::Value & doctrinesconfigs = doc["doctrinesconfigs"];
        if(doctrinesconfigs.IsArray())
        {
            QString iffcode = doc["iffcode"].GetString();
            QStringList _clusterCodes;
            if(doc.HasMember("clusterCodes") && doc["clusterCodes"].IsArray())
            {
                const rapidjson::Value & clusterCodes = doc["clusterCodes"];
                for(rapidjson::SizeType i = 0; i < clusterCodes.Size(); i++)
                {
                    _clusterCodes.append(clusterCodes[i].GetString());
                }
            }
            ret = append_doctrine_plugins(agentid,
                                          doctrinesconfigs,
                                          std::move(iffcode),
                                          std::move(_clusterCodes));
        }
    }
    else
    {
        ret = remove_doctrine_plugins(agentid);
    }
    return ret;
}


bool DoctrineClusterServiceManager::append_doctrine_plugins(const UINT64 &agentid,
                                                            const rapidjson::Value & doctrinesconfigs,
                                                            QString&& iffcode,
                                                            QStringList&& _clusterCodes)
{
    std::function<void (const rapidjson::Value & doctrinesconfigItem, const std::string &keyword, std::vector<QString> & ret)> parasevector = [](const rapidjson::Value & doctrinesconfigItem, const std::string &keyword, std::vector<QString> & ret)
    {
        if(doctrinesconfigItem.HasMember(keyword.c_str()) &&  doctrinesconfigItem[keyword.c_str()].IsArray())
        {
            ret.resize(doctrinesconfigItem[keyword.c_str()].Size());
            for(rapidjson::SizeType i = 0; i < doctrinesconfigItem[keyword.c_str()].Size(); i++)
            {
                ret[i] = doctrinesconfigItem[keyword.c_str()][i].GetString();
            }
        }
    };

    std::function<void (const rapidjson::Value & doctrinesconfigItem, const std::string &keyword, std::unordered_set<QString> & ret)> paraseset = [](const rapidjson::Value & doctrinesconfigItem, const std::string &keyword, std::unordered_set<QString> & ret)
    {
        if(doctrinesconfigItem.HasMember(keyword.c_str()) &&  doctrinesconfigItem[keyword.c_str()].IsArray())
        {
            for(rapidjson::SizeType i = 0; i < doctrinesconfigItem[keyword.c_str()].Size(); i++)
            {
                ret.insert(doctrinesconfigItem[keyword.c_str()][i].GetString());
            }
        }
    };

    bool bret = false;
    auto paredoctrinesconfig =[&agentid,&parasevector, &paraseset](const rapidjson::Value & doctrinesconfigItem, tagDoctrinesItemInfo& _tagDdoctrinesItemInfo)
    {
        if(doctrinesconfigItem.HasMember("doctOwnerAgentId") && doctrinesconfigItem["doctOwnerAgentId"].IsString() &&
            doctrinesconfigItem.HasMember("doctSignature") && doctrinesconfigItem["doctSignature"].IsString())
        {
            _tagDdoctrinesItemInfo.doctKeyword = doctrinesconfigItem["doctKeyword"].GetString();
            _tagDdoctrinesItemInfo.doctName = doctrinesconfigItem["doctName"].GetString();
            _tagDdoctrinesItemInfo.doctNameI18n = doctrinesconfigItem["doctNameI18n"].GetString();
            _tagDdoctrinesItemInfo.doctSignature = doctrinesconfigItem["doctSignature"].GetString();
            _tagDdoctrinesItemInfo.doctOwnerAgentId = QString(doctrinesconfigItem["doctOwnerAgentId"].GetString()).toULongLong();

            if(_tagDdoctrinesItemInfo.doctOwnerAgentId == agentid)
            {
                parasevector(doctrinesconfigItem, "doctTimeCondition",            _tagDdoctrinesItemInfo.doctTimeCondition);

                if(doctrinesconfigItem.HasMember("doctActions") &&  doctrinesconfigItem["doctActions"].IsArray())
                {
                    _tagDdoctrinesItemInfo.doctActions.resize(doctrinesconfigItem["doctActions"].Size());
                    for(rapidjson::SizeType i = 0; i < doctrinesconfigItem["doctActions"].Size(); i++)
                    {
                        tagDdoctrinesItemActionInfo _tagDdoctrinesItemActionInfo;
                        if(doctrinesconfigItem["doctActions"][i].HasMember("handlingAgentSelectorVer") &&  doctrinesconfigItem["doctActions"][i]["handlingAgentSelectorVer"].IsString())
                        {
                            _tagDdoctrinesItemActionInfo.handlingAgentSelectorVer = doctrinesconfigItem["doctActions"][i]["handlingAgentSelectorVer"].GetString();
                        }

                        if(doctrinesconfigItem["doctActions"][i].HasMember("repeatStatus") &&  doctrinesconfigItem["doctActions"][i]["repeatStatus"].IsString())
                        {
                            _tagDdoctrinesItemActionInfo.repeatStatus = doctrinesconfigItem["doctActions"][i]["repeatStatus"].GetString();
                            if(_tagDdoctrinesItemActionInfo.repeatStatus == "period")
                            {
                                _tagDdoctrinesItemActionInfo.m_brepeatPeriod = true;
                            }
                            else if(_tagDdoctrinesItemActionInfo.repeatStatus == "once")
                            {
                                _tagDdoctrinesItemActionInfo.m_brepeatPeriod = false;
                            }
                        }
                        else
                        {
                            _tagDdoctrinesItemActionInfo.m_brepeatPeriod = false;
                        }



                        parasevector(doctrinesconfigItem["doctActions"][i], "handlingAgentFileters",          _tagDdoctrinesItemActionInfo.handlingAgentFileters);
                        parasevector(doctrinesconfigItem["doctActions"][i], "handlingAgentSelector",          _tagDdoctrinesItemActionInfo.handlingAgentSelector);
                        if(doctrinesconfigItem["doctActions"][i].HasMember("handlingAgentActions") &&  doctrinesconfigItem["doctActions"][i]["handlingAgentActions"].IsArray())
                        {
                            for(rapidjson::SizeType j = 0; j < doctrinesconfigItem["doctActions"][i]["handlingAgentActions"].Size(); j++)
                            {
                                const rapidjson::Value &value = doctrinesconfigItem["doctActions"][i]["handlingAgentActions"][j];
                                if(value.HasMember("subject") &&  value["subject"].IsString() &&
                                    value.HasMember("keyword") &&  value["keyword"].IsString() &&
                                    value.HasMember("timeOffset") &&  (value["timeOffset"].IsDouble() || value["timeOffset"].IsInt()) &&
                                    value.HasMember("inputVar") &&  value["inputVar"].IsString())
                                {
                                    taghandlingAgentActions _taghandlingAgentActions;
                                    _taghandlingAgentActions.subject = value["subject"].GetString();
                                    _taghandlingAgentActions.keyword = value["keyword"].GetString();
                                    _taghandlingAgentActions.timeOffset = value["timeOffset"].GetInt();
                                    _taghandlingAgentActions.inputVar = value["inputVar"].GetString();
                                    _taghandlingAgentActions.inputVar.remove(QRegExp("\\s+"));
                                    _tagDdoctrinesItemActionInfo.handlingAgentActions.push_back(std::move(_taghandlingAgentActions));
                                }
                            }
                        }

                        if(!_tagDdoctrinesItemActionInfo.handlingAgentFileters.empty() &&
                            !_tagDdoctrinesItemActionInfo.handlingAgentSelector.empty() &&
                            !_tagDdoctrinesItemActionInfo.handlingAgentActions.empty())
                        {
                            _tagDdoctrinesItemInfo.doctActions[i] = std::move(_tagDdoctrinesItemActionInfo);
                        }
                    }
                }

                paraseset(doctrinesconfigItem, "doctTargetCgntvEMSigFeats",    _tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF]);
                paraseset(doctrinesconfigItem, "doctTargetCgntvSWSigFeats",    _tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF]);
                paraseset(doctrinesconfigItem, "doctTargetCgntvIFFs",          _tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVIFF]);

                if(doctrinesconfigItem.HasMember("doctRangeCondition") &&  doctrinesconfigItem["doctRangeCondition"].IsObject() &&
                    doctrinesconfigItem["doctRangeCondition"].HasMember("rangeLowerLimit") &&  (doctrinesconfigItem["doctRangeCondition"]["rangeLowerLimit"].IsDouble() || doctrinesconfigItem["doctRangeCondition"]["rangeLowerLimit"].IsInt()) &&
                    doctrinesconfigItem["doctRangeCondition"].HasMember("rangeHigherLimit") && (doctrinesconfigItem["doctRangeCondition"]["rangeHigherLimit"].IsDouble()  || doctrinesconfigItem["doctRangeCondition"]["rangeHigherLimit"].IsInt()) &&
                    doctrinesconfigItem["doctRangeCondition"].HasMember("rangeExpression") &&  doctrinesconfigItem["doctRangeCondition"]["rangeExpression"].IsString())
                {
                    if(doctrinesconfigItem["doctRangeCondition"]["rangeLowerLimit"].IsDouble())
                    {
                        _tagDdoctrinesItemInfo.doctRangeCondition_rangeLowerLimit = doctrinesconfigItem["doctRangeCondition"]["rangeLowerLimit"].GetDouble();
                    }
                    else
                    {
                        _tagDdoctrinesItemInfo.doctRangeCondition_rangeLowerLimit = doctrinesconfigItem["doctRangeCondition"]["rangeLowerLimit"].GetInt();
                    }

                    if(doctrinesconfigItem["doctRangeCondition"]["rangeHigherLimit"].IsDouble())
                    {
                        _tagDdoctrinesItemInfo.doctRangeCondition_rangeHigherLimit = doctrinesconfigItem["doctRangeCondition"]["rangeHigherLimit"].GetDouble();
                    }
                    else
                    {
                        _tagDdoctrinesItemInfo.doctRangeCondition_rangeHigherLimit = doctrinesconfigItem["doctRangeCondition"]["rangeHigherLimit"].GetInt();
                    }
                    _tagDdoctrinesItemInfo.doctRangeCondition_rangeExpression = doctrinesconfigItem["doctRangeCondition"]["rangeExpression"].GetString();
                }

                if(!_tagDdoctrinesItemInfo.doctActions.empty() &&
                    !_tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVEMSIGF].empty() &&
                    !_tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVSWSIGF].empty() &&
                    !_tagDdoctrinesItemInfo.doctTargetPlugins.plugin_match_conditions[TARGET_PLUGIN_KEYWORD_CGNTVIFF].empty() &&
                    _tagDdoctrinesItemInfo.doctTimeCondition.size() == _tagDdoctrinesItemInfo.doctActions.size())
                {
                    _tagDdoctrinesItemInfo.bvalid = true;
                    for(int j = 0 ; j < _tagDdoctrinesItemInfo.doctActions.size(); j++)
                    {
                        tagDdoctrinesItemActionInfo &_tagDdoctrinesItemActionInfo = _tagDdoctrinesItemInfo.doctActions[j];
//                        _tagDdoctrinesItemActionInfo.m_eventid = gng::GengineCommon::generate_random_positive_uint64();
                        if(_tagDdoctrinesItemInfo.doctTimeCondition[j] == "IMMED")
                        {
                            _tagDdoctrinesItemActionInfo.runningInterval = 1;
                        }
                        else
                        {
                            _tagDdoctrinesItemActionInfo.runningInterval = _tagDdoctrinesItemInfo.doctTimeCondition[j].toULongLong();
                        }
                        _tagDdoctrinesItemActionInfo.m_bTrigger = false;
                    }
                }
                else
                {
                    std::cout<<"some params no match\n";
                }
            }
            else
            {
                _tagDdoctrinesItemInfo.bvalid = false;
            }
        }
    };

#ifdef USING_CONCURRENT_HASH_MAP
    bool bExist = false;
    {
        tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::accessor _doctrinesconfigs_accessor;
        if(m_doctrinesconfigs.find(_doctrinesconfigs_accessor, agentid))
        {
            std::unordered_map<QString, tagDoctrinesItemInfo> &_doctrineitems = _doctrinesconfigs_accessor->second.m_doctrineitems;
            for(rapidjson::SizeType i = 0; i < doctrinesconfigs.Size(); i++)
            {
                QString doctSignature;
                if(doctrinesconfigs[i].HasMember("doctSignature") && doctrinesconfigs[i]["doctSignature"].IsString())
                {
                    doctSignature = doctrinesconfigs[i]["doctSignature"].GetString();
                }
                if(doctSignature.isEmpty())
                {
                    continue;
                }

                auto _doctrineitems_itor = _doctrineitems.find(doctSignature);
                if(_doctrineitems_itor != _doctrineitems.end())
                {
                    tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
                    paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
                }
                else
                {
                    tagDoctrinesItemInfo _tagDdoctrinesItemInfo;
                    paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
                    _doctrineitems.insert(std::make_pair(_tagDdoctrinesItemInfo.doctSignature, std::move(_tagDdoctrinesItemInfo)));
                }
            }
            bExist = true;
        }
    }
    if(!bExist)
    {
        std::unordered_map<QString, tagDoctrinesItemInfo> _doctrineitems;
        for(rapidjson::SizeType i = 0; i < doctrinesconfigs.Size(); i++)
        {
            tagDoctrinesItemInfo _tagDdoctrinesItemInfo;
            paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
            _doctrineitems.insert(std::make_pair(_tagDdoctrinesItemInfo.doctSignature, std::move(_tagDdoctrinesItemInfo)));
        }
        tagDdoctrinesInfo _tagDdoctrinesInfo{agentid,
                                             gng::GengineCommon::generate_random_positive_uint64(),
                                             AGENT_CHECK_INTERVAL,
                                             std::move(iffcode),
                                             std::move(_clusterCodes),
                                             std::move(_doctrineitems)};

        {
            tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::accessor _doctrinesconfigs_accessor;

            m_doctrinesconfigs.insert(_doctrinesconfigs_accessor, agentid);
            _doctrinesconfigs_accessor->second = std::move(_tagDdoctrinesInfo);
            const tagDdoctrinesInfo &_tagDdoctrinesInfo_tmp = _doctrinesconfigs_accessor->second;
            eventutils::tagEventInfo eventinfo;
            eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
            eventinfo.m_eventId = _tagDdoctrinesInfo_tmp.checkeventid;
            eventinfo.timeout = _tagDdoctrinesInfo_tmp.runningInterval;
            eventinfo.bEnableAdjustSpeed = false;
            eventinfo.bEnablePause = false;
            eventinfo.repeattimes = 0;
            eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER;
            TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            eventinfo.peventpayload.m_itime = curtimestamp + _tagDdoctrinesInfo_tmp.runningInterval;

            eventparam::event_param_ptr_obj *ptirgger_runtimej = new eventparam::event_param_ptr_obj(agentid, (void*)&_tagDdoctrinesInfo_tmp,E_EVENT_PLUGIN_TYPE_AGENT_CHECK);
            if(ptirgger_runtimej)
            {
                eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
            }
            m_pStepEventDriver->addevent_run(std::move(eventinfo));
        }
    }
#else
    {
        QWriteLocker locker(&m_doctrinesconfigs_mutex);
        auto _doctrinesconfigs_itor = m_doctrinesconfigs.find(agentid);
        if(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
        {
            std::unordered_map<QString, tagDoctrinesItemInfo> &_doctrineitems = _doctrinesconfigs_itor->second.m_doctrineitems;
            for(rapidjson::SizeType i = 0; i < doctrinesconfigs.Size(); i++)
            {
                QString doctSignature;
                if(doctrinesconfigs[i].HasMember("doctSignature") && doctrinesconfigs[i]["doctSignature"].IsString())
                {
                    doctSignature = doctrinesconfigs[i]["doctSignature"].GetString();
                }
                if(doctSignature.isEmpty())
                {
                    continue;
                }

                auto _doctrineitems_itor = _doctrineitems.find(doctSignature);
                if(_doctrineitems_itor != _doctrineitems.end())
                {
                    tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
                    paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
                }
                else
                {
                    tagDoctrinesItemInfo _tagDdoctrinesItemInfo;
                    paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
                    _doctrineitems.insert(std::make_pair(_tagDdoctrinesItemInfo.doctSignature, std::move(_tagDdoctrinesItemInfo)));
                }
            }
        }
        else
        {
            std::unordered_map<QString, tagDoctrinesItemInfo> _doctrineitems;
            for(rapidjson::SizeType i = 0; i < doctrinesconfigs.Size(); i++)
            {
                tagDoctrinesItemInfo _tagDdoctrinesItemInfo;
                paredoctrinesconfig(doctrinesconfigs[i], _tagDdoctrinesItemInfo);
                _doctrineitems.insert(std::make_pair(_tagDdoctrinesItemInfo.doctSignature, std::move(_tagDdoctrinesItemInfo)));
            }
            tagDdoctrinesInfo _tagDdoctrinesInfo{agentid,
                                                 gng::GengineCommon::generate_random_positive_uint64(),
                                                 AGENT_CHECK_INTERVAL,
                                                 std::move(iffcode),
                                                 std::move(_clusterCodes),
                                                 std::move(_doctrineitems)};

            m_doctrinesconfigs.insert(std::make_pair(agentid,std::move(_tagDdoctrinesInfo)));
            const tagDdoctrinesInfo &_tagDdoctrinesInfo_tmp = m_doctrinesconfigs.at(agentid);
            eventutils::tagEventInfo eventinfo;
            eventinfo.e_update_type = eventutils::E_EVENT_UPDATE_TYPE_REPEAT_PERIOD;
            eventinfo.m_eventId = _tagDdoctrinesInfo_tmp.checkeventid;
            eventinfo.timeout = _tagDdoctrinesInfo_tmp.runningInterval;
            eventinfo.bEnableAdjustSpeed = false;
            eventinfo.bEnablePause = false;
            eventinfo.repeattimes = 0;
            eventinfo.peventpayload.m_eventtype = E_EVENT_TYPE_ID_PROCESS_TRIGGER;
            TIMESTAMP_TYPE curtimestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            eventinfo.peventpayload.m_itime = curtimestamp + _tagDdoctrinesInfo_tmp.runningInterval;

            eventparam::event_param_ptr_obj *ptirgger_runtimej = new eventparam::event_param_ptr_obj(agentid, (void*)&_tagDdoctrinesInfo_tmp,E_EVENT_PLUGIN_TYPE_AGENT_CHECK);
            if(ptirgger_runtimej)
            {
                eventinfo.peventpayload.append_event_param_ptr(ptirgger_runtimej, true);
            }
            m_pStepEventDriver->addevent_run(std::move(eventinfo));
        }
    }
#endif
    return bret;
}

bool DoctrineClusterServiceManager::remove_doctrine_plugins(const UINT64 &agentid)
{

#ifdef USING_CONCURRENT_HASH_MAP
    tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::accessor _doctrinesconfigs_accessor;
    if(m_doctrinesconfigs.find(_doctrinesconfigs_accessor, agentid))
    {
        m_pStepEventDriver->stop_clearevent(_doctrinesconfigs_accessor->second.checkeventid);
        auto _doctrineitems_itor = _doctrinesconfigs_accessor->second.m_doctrineitems.begin();
        while(_doctrineitems_itor != _doctrinesconfigs_accessor->second.m_doctrineitems.end())
        {
            tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
            if(_tagDdoctrinesItemInfo.bvalid)
            {
                for(int j = 0 ; j < _tagDdoctrinesItemInfo.doctActions.size(); j++)
                {
                    tagDdoctrinesItemActionInfo &_tagDdoctrinesItemActionInfo = _tagDdoctrinesItemInfo.doctActions[j];
                    auto _eventid_itor = _tagDdoctrinesItemActionInfo.handing_id_key_eventid.begin();
                    while(_eventid_itor != _tagDdoctrinesItemActionInfo.handing_id_key_eventid.end())
                    {
                        m_pStepEventDriver->stop_clearevent(_eventid_itor->second);
                        _eventid_itor++;
                    }
                }
            }
            _doctrineitems_itor++;
        }
        m_doctrinesconfigs.erase(_doctrinesconfigs_accessor);
        return true;
    }
#else

    QWriteLocker locker(&m_doctrinesconfigs_mutex);
    auto _doctrinesconfigs_itor = m_doctrinesconfigs.find(agentid);
    if(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
    {
        m_pStepEventDriver->stop_clearevent(_doctrinesconfigs_itor->second.checkeventid);
        auto _doctrineitems_itor = _doctrinesconfigs_itor->second.m_doctrineitems.begin();
        while(_doctrineitems_itor != _doctrinesconfigs_itor->second.m_doctrineitems.end())
        {
            tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
            if(_tagDdoctrinesItemInfo.bvalid)
            {
                for(int j = 0 ; j < _tagDdoctrinesItemInfo.doctActions.size(); j++)
                {
                    tagDdoctrinesItemActionInfo &_tagDdoctrinesItemActionInfo = _tagDdoctrinesItemInfo.doctActions[j];
                    auto _eventid_itor = _tagDdoctrinesItemActionInfo.handing_id_key_eventid.begin();
                    while(_eventid_itor != _tagDdoctrinesItemActionInfo.handing_id_key_eventid.end())
                    {
                        m_pStepEventDriver->stop_clearevent(_eventid_itor->second);
                        _eventid_itor++;
                    }
                }
            }
            _doctrineitems_itor++;
        }
        m_doctrinesconfigs.erase(_doctrinesconfigs_itor);
        return true;
    }
#endif
    return false;
}

void DoctrineClusterServiceManager::agent_reset()
{
#ifdef USING_CONCURRENT_HASH_MAP
    std::vector<uint64_t> keys;
    keys.reserve(m_doctrinesconfigs.size());
    auto _doctrinesconfigsitor = m_doctrinesconfigs.begin();
    while(_doctrinesconfigsitor != m_doctrinesconfigs.end())
    {
        keys.push_back(_doctrinesconfigsitor->first);
        _doctrinesconfigsitor++;
    }
    for(auto key:keys)
    {
        tbb::concurrent_hash_map<uint64_t, tagDdoctrinesInfo>::accessor _doctrinesconfigs_accessor;
        if(m_doctrinesconfigs.find(_doctrinesconfigs_accessor, key))
        {
            m_pStepEventDriver->stop_clearevent(_doctrinesconfigs_accessor->second.checkeventid);
            auto _doctrineitems_itor = _doctrinesconfigs_accessor->second.m_doctrineitems.begin();
            while(_doctrineitems_itor != _doctrinesconfigs_accessor->second.m_doctrineitems.end())
            {
                tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
                if(_tagDdoctrinesItemInfo.bvalid)
                {
                    for(int j = 0 ; j < _tagDdoctrinesItemInfo.doctActions.size(); j++)
                    {
                        tagDdoctrinesItemActionInfo &_tagDdoctrinesItemActionInfo = _tagDdoctrinesItemInfo.doctActions[j];
                        auto _eventid_itor = _tagDdoctrinesItemActionInfo.handing_id_key_eventid.begin();
                        while(_eventid_itor != _tagDdoctrinesItemActionInfo.handing_id_key_eventid.end())
                        {
                            m_pStepEventDriver->stop_clearevent(_eventid_itor->second);
                            _eventid_itor++;
                        }
                    }
                }
                _doctrineitems_itor++;
            }
            m_doctrinesconfigs.erase(_doctrinesconfigs_accessor);
        }
    }
#else
    QWriteLocker locker(&m_doctrinesconfigs_mutex);
    auto _doctrinesconfigs_itor = m_doctrinesconfigs.begin();
    while(_doctrinesconfigs_itor != m_doctrinesconfigs.end())
    {
        m_pStepEventDriver->stop_clearevent(_doctrinesconfigs_itor->second.checkeventid);
        auto _doctrineitems_itor = _doctrinesconfigs_itor->second.m_doctrineitems.begin();
        while(_doctrineitems_itor != _doctrinesconfigs_itor->second.m_doctrineitems.end())
        {
            tagDoctrinesItemInfo &_tagDdoctrinesItemInfo = _doctrineitems_itor->second;
            if(_tagDdoctrinesItemInfo.bvalid)
            {
                for(int j = 0 ; j < _tagDdoctrinesItemInfo.doctActions.size(); j++)
                {
                    tagDdoctrinesItemActionInfo &_tagDdoctrinesItemActionInfo = _tagDdoctrinesItemInfo.doctActions[j];
                    auto _eventid_itor = _tagDdoctrinesItemActionInfo.handing_id_key_eventid.begin();
                    while(_eventid_itor != _tagDdoctrinesItemActionInfo.handing_id_key_eventid.end())
                    {
                        m_pStepEventDriver->stop_clearevent(_eventid_itor->second);
                        _eventid_itor++;
                    }
                }
            }
            _doctrineitems_itor++;
        }
        _doctrinesconfigs_itor++;
    }
    m_doctrinesconfigs.clear();
#endif

    deal_status_to_gaeactor_hub_manager(true);
#ifdef USING_TRANS_BY_ECAL
    gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
#endif

    {
        QMutexLocker _followagent_using_mutexlocker(&m_followagent_using_mutex);
        m_agent_followagent_using.clear();
    }

    {
        QMutexLocker _targethanding_followagent_using_mutexlocker(&m_targethanding_followagent_using_mutex);
        m_targethanding_followagent_using.clear();
    }
    gaeacomm::ConnectionRedis::getInstance().reset_ooda_update_frames();
#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
    m_agent_changed_sync_data_index = 0;    
    publish_agent_update_index(m_agent_changed_sync_data_index);
#endif
    std::cout<<"reset---------------------------------\n";
}

}
