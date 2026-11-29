#pragma execution_character_set("utf-8")
#include "gaeactor_hub_manager.h"

#include "loghelper.h"
#include "httpserver.h"
#ifdef Q_OS_WIN32
#include <winsock2.h>
#endif
#include "httpclientinstance.h"
#include "./src/OriginalThread.h"
#include "./src/OriginalDateTime.h"
#include "AosKernelCommon.h"
#include "runningmodeconfig.h"
#include "KlusterWebSocketServer.h"
#include <QByteArray>
#include <QJsonObject>
#include <QMetaType>
#include "gaeactor_comm_interface.h"
#include "GaeaComm.h"
#include "settingsconfig.h"
#include "StateEvaluatorSpaceManager.h"
#include "ExprtkScriptFunctionPool.h"
#include "./InstagentScript/InstagentAxnScript.h"
#include "./InstagentScript/InstagentOODAScript.h"
#include "review_manager.h"

namespace geactorhubmanager {
namespace {
constexpr int kHubControlHttpTimeoutSeconds = 1;

QString normalizeLocalConnectUrl(QString url)
{
    url = url.trimmed();
    url.replace("http://0.0.0.0:", "http://127.0.0.1:");
    url.replace("https://0.0.0.0:", "https://127.0.0.1:");
    return url;
}

QString buildHubControlUrl(const QString &endpoint)
{
    QString path = endpoint.trimmed();
    if(path.startsWith("http://") || path.startsWith("https://"))
    {
        return normalizeLocalConnectUrl(path);
    }

    while(path.startsWith('/'))
    {
        path.remove(0, 1);
    }
    return QString("%1/%2")
        .arg(normalizeLocalConnectUrl(SettingsConfig::getInstance().gaeactor_hub_http_url()))
        .arg(path);
}
}

GaeactorHubManager &GaeactorHubManager::getInstance()
{
    static GaeactorHubManager gaeactorhubmanager;
    return gaeactorhubmanager;
}

GaeactorHubManager::GaeactorHubManager(QObject *parent)
    :QObject(parent),
    m_phttpserver(nullptr),
    m_pHttpServerRunningThread(nullptr),
    m_logWbs(nullptr),
    m_group_status(E_GROUP_STATUS_UNREADY),
    m_speed(1.0),
    m_ctrlparam("unkwon")
{
    m_stepinterval = SettingsConfig::getInstance().base_step_timeinterval();
    /*

      CodeAnchor: lrb6vkfiQj

     */
    m_phttpserver = new HttpServer(this);
    m_phttpserver->setDataCallback(std::bind(&GaeactorHubManager::httpdatareceive_callback,this, std::placeholders::_1, std::placeholders::_2));

    m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&GaeactorHubManager::thread_httpserver_callback_Loop, this, std::placeholders::_1),this);

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
#ifdef USING_ECAL_SUB_WITH_ECAL_PUB
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH
                                        );
#else

        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE  |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE
                                        );
#endif
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif


        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),m_gaeactorhub_sets_hashmap_val);
        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets(), m_sensorclusterservice_sets_hashmap_val);
        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_commclusterservice_sets(),m_commclusterservice_sets_hashmap_val);
        std::cout<<"gaeactorhub_sets size "<<m_gaeactorhub_sets_hashmap_val.size()<<" sensorclusterservice_sets size "<<m_sensorclusterservice_sets_hashmap_val.size()<<" commclusterservice_sets size "<<m_commclusterservice_sets_hashmap_val.size()<<std::endl;


        check_rebuild_gaeactorhub_sensorclusterservice();
    }
    m_publish_process_status = gaeactorcomm::GaeactorComm::getInstance().allocPublishTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_GAEACTOR_PROCESS_STATUS_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    m_subscribe_sensorclusterervice_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SENSORCLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_commclusterservice_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMCLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_commphysicslayerservice_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMPHYSICALLAYERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_cognitiveclusterservice_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COGNITIVECLUSTERSERVICE_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);
    m_subscribe_gaeactorhub_status = gaeactorcomm::GaeactorComm::getInstance().allocSubscribeTopicChannel(SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR).c_str(), E_COMM_CHANNEL_DATE_TYPE_STRING);

    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_sensorclusterervice_status,std::bind(&GaeactorHubManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_commclusterservice_status,std::bind(&GaeactorHubManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_commphysicslayerservice_status,std::bind(&GaeactorHubManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_cognitiveclusterservice_status,std::bind(&GaeactorHubManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));
    gaeactorcomm::GaeactorComm::getInstance().set_string_data_callback(m_subscribe_gaeactorhub_status,std::bind(&GaeactorHubManager::deal_receive_data_callback,this,std::placeholders::_1,std::placeholders::_2));

    qRegisterMetaType<QJsonObject>("QJsonObject");
    connect(this, &GaeactorHubManager::deal_sim_ctrl_sig, this, &GaeactorHubManager::deal_sim_ctrl_slot, Qt::QueuedConnection);
    connect(this, &GaeactorHubManager::deal_sim_review_ctrl_sig, this, &GaeactorHubManager::deal_sim_review_ctrl_slot, Qt::QueuedConnection);
    connect(this, &GaeactorHubManager::deal_sim_review_sig, this, &GaeactorHubManager::deal_sim_review_slot, Qt::QueuedConnection);
    connect(this, &GaeactorHubManager::deal_record_ctrl_sig, this, &GaeactorHubManager::deal_record_ctrl_slot, Qt::QueuedConnection);
    connect(this, &GaeactorHubManager::environment_init_succeed_sig, this, &GaeactorHubManager::environment_init_succeed_slot, Qt::QueuedConnection);

    QString localip = SettingsConfig::getInstance().gaeactor_hub_manager_localip();
    if (m_logWbs == nullptr)
    {
        m_logWbs = new KlusterWebSocketServer("log server", localip.toStdString().c_str(), SettingsConfig::getInstance().gaeactor_hub_manager_websocketport(), nullptr);
        m_logWbs->set_recive_data_callback_func(std::bind(&GaeactorHubManager::websocket_receive_callback,this,std::placeholders::_1,std::placeholders::_2));

        m_logWbs->listen();
    }
    ReviewManager::getInstance().review_speed();

    m_group_status = E_GROUP_STATUS_GAEACTOR_HUB_MANAGER_READY;

    init_script_componments();
}


GaeactorHubManager::~GaeactorHubManager()
{
    if(m_pHttpServerRunningThread)
    {
        delete m_pHttpServerRunningThread;
        m_pHttpServerRunningThread = nullptr;
    }
    gaeactorcomm::GaeactorComm::getInstance().removeTopicChannel(m_publish_process_status);

    if(m_pActionScript)
    {
        delete m_pActionScript;
    }

    if(m_pOODAScript)
    {
        delete m_pOODAScript;
    }

    if(m_logWbs)
    {
        m_logWbs->deleteLater();
    }
    if(m_phttpserver)
    {
        delete m_phttpserver;
    }
    clear_script_componments();
}

//void GaeactorHubManager::redis_callback(const char *channel, const char *data, RedisManager::ENUM_DATA_OPREATE type, const std::string &cmdstr)
//{
//    if(RedisManager::ENUM_DATA_OPREATE_SET && data == nullptr)
//    {
//        return;
//    }
//    QString val = QString::fromStdString(data);
//    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
//    auto operatetype = jsonobj.value("operatetype").toBool();
//    auto infotype = jsonobj.value("infotype").toString();
//    if(infotype == "gaeactorhub_update" && SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR) == std::string(channel))
//    {
//        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_gaeactorhub_sets(),m_gaeactorhub_sets_hashmap_val);
//        std::cout<<"gaeactorhub_sets size "<<m_gaeactorhub_sets_hashmap_val.size()<<" sensorclusterservice_sets size "<<m_sensorclusterservice_sets_hashmap_val.size()<<" commclusterservice_sets size "<<m_commclusterservice_sets_hashmap_val.size()<<std::endl;
//    }
//    else if(infotype == "sensorclusterservice_update" && std::string(ECAL_CHANNEL_SENSORCLUSTERSERVICE_SETS_CHANGED_STR) == std::string(channel))
//    {
//        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_sensorclusterservice_sets(),m_sensorclusterservice_sets_hashmap_val);
//        if(operatetype)
//        {
//            auto sensorclusterservice_channel = "sensorclusterservice_"+jsonobj.value("sensorclusterserviceid").toString();
//            check_rebuild_gaeactorhub_sensorclusterservice(sensorclusterservice_channel);
//        }
//        std::cout<<"gaeactorhub_sets size "<<m_gaeactorhub_sets_hashmap_val.size()<<" sensorclusterservice_sets size "<<m_sensorclusterservice_sets_hashmap_val.size()<<" commclusterservice_sets size "<<m_commclusterservice_sets_hashmap_val.size()<<std::endl;
//    }
//    else if(infotype == "commclusterservice_update" && std::string(ECAL_CHANNEL_COMMCLUSTERSERVICE_SETS_CHANGED_STR) == std::string(channel))
//    {
//        RedisManager::getInstance().get_hash_map(gaeacomm::ConnectionRedis::get_commclusterservice_sets(),m_commclusterservice_sets_hashmap_val);
//        std::cout<<"gaeactorhub_sets size "<<m_gaeactorhub_sets_hashmap_val.size()<<" sensorclusterservice_sets size "<<m_sensorclusterservice_sets_hashmap_val.size()<<" commclusterservice_sets size "<<m_commclusterservice_sets_hashmap_val.size()<<std::endl;
//    }
////    else if(infotype == "agent_update" && std::string(ECAL_CHANNEL_GAEACTORHUB_AGENT_CHANGED_STR) == std::string(channel))
////    {
////        auto gaeactor_hub_id = jsonobj.value("gaeactorhubid").toString();
////        auto agentid = jsonobj.value("agentid").toString();
////        std::string agent_id;
////        if(operatetype &&
////            RedisData::getInstance().get_hash("gaeactorhub_"+gaeactor_hub_id.toStdString(),"agent_"+agentid.toStdString(),agent_id) &&
////            QString::fromStdString(agent_id) == val)
////        {
////            std::cout<<"gaeactorhub_agent_changed key: "<<channel<<" value "<<data<<" +++++++++++++++++add+++++++++++++++++ succeed "<<std::endl;
////        }
////        else
////        {
////            std::cout<<"gaeactorhub_agent_changed key: "<<channel<<" value "<<data<<" -----------------remove----------------- succeed "<<std::endl;
////        }
////    }
//    else if(infotype == "sensingmedia_update" && std::string("gaeactorhub_agent_sensingmedia_changed") == std::string(channel))
//    {
//        auto agentid = jsonobj.value("agentid").toString();
//        auto modsigid = jsonobj.value("modsigid").toString();
//        auto operatetype = jsonobj.value("operatetype").toBool();
//        QString info;
//        std::string smd_modsig_id;
//        if(operatetype &&
//            RedisManager::getInstance().get_hash(gaeacomm::ConnectionGraph::get_agent_hash_head(agentid.toULongLong()).toStdString(),"modsig_"+modsigid.toStdString(),smd_modsig_id) &&
//            QString::fromStdString(smd_modsig_id) == val)
//        {
//            info = "+++add+++";
//        }
//        else
//        {
//            info = "---rem---";
//        }
//        for(auto itor = m_sensorclusterservice_sets_hashmap_val.begin(); itor != m_sensorclusterservice_sets_hashmap_val.end();itor++)
//        {
//            //std::cout<<"gaeactorhub_agent_sensingmedia_changed key: "<<itor->first.toStdString()<<" *****************to update sensorplugin***************** "<<info.toStdString()<<std::endl;
//            //RedisData::getInstance().publish_hash(itor->first.toStdString(), val.toStdString());
//        }
//    }
//}

void GaeactorHubManager::check_rebuild_gaeactorhub_sensorclusterservice(const QString &sensorclusterservice_channel)
{
    if(!sensorclusterservice_channel.isEmpty())
    {
        for(auto itor = m_gaeactorhub_sets_hashmap_val.begin(); itor != m_gaeactorhub_sets_hashmap_val.end(); itor++)
        {
            auto gaeactorhub_key = itor->first;
            std::unordered_map<QString,std::string> _gaeactorhub_agents_hashmap_val;
            RedisManager::getInstance().get_hash_map(gaeactorhub_key.toStdString(),_gaeactorhub_agents_hashmap_val);

            for(auto itor2 = _gaeactorhub_agents_hashmap_val.begin(); itor2 != _gaeactorhub_agents_hashmap_val.end(); itor2++)
            {
                auto agent_key = itor2->first;
                std::unordered_map<QString,std::string> _gaeactorhub_agents_sensingmediad_hashmap_val;
                RedisManager::getInstance().get_hash_map(agent_key.toStdString(),_gaeactorhub_agents_sensingmediad_hashmap_val);
                for(auto itor3 = _gaeactorhub_agents_sensingmediad_hashmap_val.begin(); itor3 != _gaeactorhub_agents_sensingmediad_hashmap_val.end(); itor3++)
                {
                    QString val = QString::fromStdString(itor3->second);
                    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);

                    auto infotype = jsonobj.value("infotype").toString();
                    if(infotype == "sensingmedia_update" )
                    {
                        //RedisData::getInstance().publish_hash(sensorclusterservice_channel.toStdString(), val.toStdString());
                    }
                }
            }
        }
    }
    else
    {
        if(!m_sensorclusterservice_sets_hashmap_val.empty())
        {
            for(auto itor = m_gaeactorhub_sets_hashmap_val.begin(); itor != m_gaeactorhub_sets_hashmap_val.end(); itor++)
            {
                auto gaeactorhub_key = itor->first;
                std::unordered_map<QString,std::string> _gaeactorhub_agents_hashmap_val;
                RedisManager::getInstance().get_hash_map(gaeactorhub_key.toStdString(),_gaeactorhub_agents_hashmap_val);

                for(auto itor2 = _gaeactorhub_agents_hashmap_val.begin(); itor2 != _gaeactorhub_agents_hashmap_val.end(); itor2++)
                {
                    auto agent_key = itor2->first;
                    std::unordered_map<QString,std::string> _gaeactorhub_agents_sensingmediad_hashmap_val;
                    RedisManager::getInstance().get_hash_map(agent_key.toStdString(),_gaeactorhub_agents_sensingmediad_hashmap_val);
                    for(auto itor3 = _gaeactorhub_agents_sensingmediad_hashmap_val.begin(); itor3 != _gaeactorhub_agents_sensingmediad_hashmap_val.end(); itor3++)
                    {
                        QString val = QString::fromStdString(itor3->second);
                        QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);

                        auto infotype = jsonobj.value("infotype").toString();
                        if(infotype == "sensingmedia_update" )
                        {
                            for(auto _sensorclusterservice_sets_hashmap_valitor = m_sensorclusterservice_sets_hashmap_val.begin(); _sensorclusterservice_sets_hashmap_valitor != m_sensorclusterservice_sets_hashmap_val.end();_sensorclusterservice_sets_hashmap_valitor++)
                            {
                                //RedisData::getInstance().publish_hash(_sensorclusterservice_sets_hashmap_valitor->first.toStdString(), val.toStdString());
                            }
                        }
                    }
                }
            }
        }
    }

}

void GaeactorHubManager::websocket_receive_callback(const BYTE *pOriginData, const UINT32 &userPayloadSize)
{
    QByteArray by((const char *)pOriginData, userPayloadSize);
    QString str(by);
    if(str == "environment_init")
    {
        //reset_process();
        {
            QJsonObject json;
            json.insert("title", "environment");
            json.insert("flight",str);
            json.insert("reson", str);
            json.insert("type", "runtime");
            json.insert("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
            if (m_logWbs)
            {
                m_logWbs->SendTextMessage(aos::AosKernelCommon::json_object_to_string(json));
            }

        }
        str+="_succeed";
        {
            QJsonObject json;
            json.insert("title", "environment");
            json.insert("flight",str);
            json.insert("reson", str);
            json.insert("type", "runtime");
            json.insert("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
            if (m_logWbs)
            {
                m_logWbs->SendTextMessage(aos::AosKernelCommon::json_object_to_string(json));
            }
        }

        emit environment_init_succeed_sig();
    }
}


void GaeactorHubManager::start_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->start();
    }
}

void GaeactorHubManager::stop_HttpServer()
{
    if(m_pHttpServerRunningThread)
    {
        m_pHttpServerRunningThread->stop();
    }
}


void GaeactorHubManager::run()
{

    /*

      CodeAnchor: 3NnIF7Dof1

     */
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_939_MODE())
    {
        runningmode::RunningModeConfig::getInstance().restart_process("TierAirlineAirPortSimulation");
        //            runningmode::RunningModeConfig::getInstance().restart_process("LaViCDesktop");
    }

    /*

      CodeAnchor: t9c7EFSm5h

     */
    start_HttpServer();
}

void GaeactorHubManager::stop()
{
    stop_HttpServer();
}


void GaeactorHubManager::thread_httpserver_callback_Loop(void *param)
{
    /*

      CodeAnchor: GjrP3szWQE

     */
    m_phttpserver->run();
    stdutils::OriDateTime::sleep(1);
}

bool GaeactorHubManager::httpdatareceive_callback(E_DATA_TYPE eDataType, const QJsonObject &obj)
{
    switch(eDataType)
    {
    case E_DATA_TYPE_SIM_DATA:
    {
    }break;
    case E_DATA_TYPE_SIM_CTRL:
    {
        emit deal_sim_ctrl_sig(obj);
    }break;
    case E_DATA_TYPE_SIM_REVIEW_CTRL:
    {
        emit deal_sim_review_ctrl_sig(obj);
    }break;
    case E_DATA_TYPE_SIM_REVIEW_DATA:
    {
        emit deal_sim_review_sig(obj);
    }break;
    case E_DATA_TYPE_RECORD_CTRL:
    {
        emit deal_record_ctrl_sig(obj);
    }break;

    }
    return true;
}

void GaeactorHubManager::reset_process(bool bstart, const QString &simid)
{
    QString base_log_dir;
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#if 0
        if(RedisManager::getInstance().flushall(false))
        {
            std::cout<<"redis -- FLUSHALL"<<std::endl;
        }
#else
        if(RedisManager::getInstance().del(false,""))
        {
            std::cout<<"redis -- DELEALL"<<std::endl;
        }
#endif
    }
    if(bstart)
    {
        if(m_first_start)
        {
            m_first_start = false;
            ReviewManager::rmdirs(SettingsConfig::getInstance().get_base_log_dir());
        }
        SettingsConfig::getInstance().updateLogDir(simid);
        base_log_dir = SettingsConfig::getInstance().get_base_log_dir();

        auto get_redis_base_log_dir_channel=[]()
        {
            return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
        };

        RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),base_log_dir.toStdString());
        std::stringstream ss;
        std::cout<<"reset update redis and ecal channel base_log_dir "<<base_log_dir.toStdString()<<"\n";
        TRACE_LOG_PRINT_EX2(ss);
        std::cout<<ss.str();
    }
    /////////////////////////////////////////////////////////////////////////////////
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
//#if 0
//        if(RedisManager::getInstance().flushall(false))
//        {
//            std::cout<<"redis -- FLUSHALL"<<std::endl;
//        }
//#else
//        if(RedisManager::getInstance().del(false,""))
//        {
//            std::cout<<"redis -- DELEALL"<<std::endl;
//        }
//#endif

        gaeacomm::GaeaComm::getInstance().conn_channel().resetdb();
        //重置sensorcluster
        QString sensorCorePlugin = "sensorcluster_direct";
        QJsonObject sensorCorePluginSettings;
        QString sensorFusionUnitPlugin = "sensorfusionunit_simple_target_id_fusion";
        QJsonObject sensorFusionUnitPluginSettings;

        QJsonObject jsonobj;
        jsonobj.insert("infotype","sensingmedia_update");
        jsonobj.insert("operatetype",false);
        jsonobj.insert("agentid","");
        jsonobj.insert("modsigid","");
        jsonobj.insert("usage",0);
        jsonobj.insert("sensorCorePlugin",sensorCorePlugin);
        jsonobj.insert("sensorCorePluginSettings",sensorCorePluginSettings);
        jsonobj.insert("sensorFusionUnitPlugin",sensorFusionUnitPlugin);
        jsonobj.insert("sensorFusionUnitPluginSettings",sensorFusionUnitPluginSettings);
        jsonobj.insert("iffcode","");
        jsonobj.insert("clusterCodes",QJsonArray());
        jsonobj.insert("status","reset");
        if(bstart && !base_log_dir.isEmpty())
        {
            jsonobj.insert("base_log_dir",base_log_dir);
        }
        QString val = aos::AosKernelCommon::json_object_to_string(jsonobj);

        gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_process_status, val.toStdString());

        std::cout<<"sensorcluster reset---------------------------------\n";

        //重置sensorcluster
        QJsonObject jsonobj2;
        jsonobj2.insert("infotype", "agent_update");
        jsonobj2.insert("operatetype", false);
        jsonobj2.insert("gaeactorhubid", "");
        jsonobj2.insert("agentid", "");
        jsonobj2.insert("agentkey", "");
        jsonobj2.insert("patternsig", "");

        jsonobj2.insert("commStackConfig", QJsonObject());
        jsonobj2.insert("cognitiveConfig", QJsonObject());
        jsonobj2.insert("status","reset");
        if(bstart && !base_log_dir.isEmpty())
        {
            jsonobj2.insert("base_log_dir",base_log_dir);
        }
        jsonobj2.insert("iffcode", "");
        jsonobj2.insert("clusterCodes", QJsonObject());
        jsonobj2.insert("doctrinesconfigs", QJsonArray());
        val = aos::AosKernelCommon::json_object_to_string(jsonobj2);
        gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_process_status, val.toStdString());
        std::cout<<"commcluster reset---------------------------------\n";
    }

    m_speed = 1.0;
    m_stepinterval = SettingsConfig::getInstance().base_step_timeinterval();
}

void GaeactorHubManager::clear_script_componments()
{

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        delete m_pStateEvaluatorSpaceManager;
        m_pStateEvaluatorSpaceManager = nullptr;
    }

    if(m_pExprtkScriptFunctionPool)
    {
        delete m_pExprtkScriptFunctionPool;
        m_pExprtkScriptFunctionPool = nullptr;
    }
#endif
}


void GaeactorHubManager::___script_init_share_variable__(iagnt::InstagentScriptBase *pScript)
{
    if(nullptr == pScript)
    {
        return;
    }

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    auto bind_space_to_script = [&](const QString& spacename)
    {
        if(m_pStateEvaluatorSpaceManager)
        {
            iagnt::StateEvaluatorSpace *pStateEvaluatorSpace  = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
            if(pStateEvaluatorSpace)
            {
                EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
                if(ptr)
                {
                    if(iagnt::StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE ==  pStateEvaluatorSpace->getEvaluatorType())
                    {
                        NUMERICAL_TYPE * dptr = reinterpret_cast<NUMERICAL_TYPE *>(ptr);
                        if(dptr)
                        {
                            pScript->insert_variable_by_default(spacename, dptr);
                        }
                    }
                    else if (iagnt::StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING ==  pStateEvaluatorSpace->getEvaluatorType())
                    {
                        STRING_TYPE * dptr = reinterpret_cast<STRING_TYPE *>(ptr);
                        if(dptr)
                        {
                            pScript->insert_variable_by_default(spacename, dptr);
                        }
                    }
                }
            }
        }
    };

    iagnt::EvaluatorKeys keys;
    bind_space_to_script(keys.key_fbb_alon);
    bind_space_to_script(keys.key_fbb_alat);
    bind_space_to_script(keys.key_fbb_ahgt);
    bind_space_to_script(keys.key_fbb_aref);
    bind_space_to_script(keys.key_fbb_asimtime);
    bind_space_to_script(keys.key_fbb_aid);
    bind_space_to_script(keys.key_fbb_abdist);
    bind_space_to_script(keys.key_fbb_usage);
    bind_space_to_script(keys.key_fbb_modsig);
    bind_space_to_script(keys.key_fbb_field);

    bind_space_to_script(keys.key_fbb_poi_key);
    bind_space_to_script(keys.key_fbb_bid);
    bind_space_to_script(keys.key_fbb_blon);
    bind_space_to_script(keys.key_fbb_blat);
    bind_space_to_script(keys.key_fbb_bhgt);
    bind_space_to_script(keys.key_fbb_bref);
    bind_space_to_script(keys.key_fbb_bsimtime);

    bind_space_to_script(keys.key_fbb_event_type);
    bind_space_to_script(keys.key_fbb_event_timestamp);
    bind_space_to_script(keys.key_fbb_a_sensingid);
    bind_space_to_script(keys.key_fbb_self_id);
    bind_space_to_script(keys.key_fbb_self_iffcode);
    bind_space_to_script(keys.key_fbb_a_iffcode);
    bind_space_to_script(keys.key_fbb_b_iffcode);
    bind_space_to_script(keys.key_fbb_sensorulidType);
    bind_space_to_script(keys.key_fbb_entityulidType);
#endif
}


void GaeactorHubManager::___script_init_share_function__(iagnt::InstagentScriptBase *pScript)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(pScript)
    {
        if(m_pExprtkScriptFunctionPool)
        {
            pScript->add_function_ptr(m_pExprtkScriptFunctionPool);
        }
    }
#endif
}
void GaeactorHubManager::init_share_variable()
{

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->init();
    }
#endif
}

void GaeactorHubManager::reset_share_variable()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->reset();
    }
#endif
}

void GaeactorHubManager::init_script_componments()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    this->m_pStateEvaluatorSpaceManager = new iagnt::StateEvaluatorSpaceManager(nullptr);

    init_share_variable();

    this->m_pExprtkScriptFunctionPool = new iagnt::ExprtkScriptFunctionPool(nullptr);
    if(m_pExprtkScriptFunctionPool)
    {
        m_pExprtkScriptFunctionPool->init_functions(nullptr);
    }
#endif
    m_pActionScript = new iagnt::InstagentAxnScript(nullptr);
    m_pOODAScript = new iagnt::InstagentOODAScript(nullptr);
}

bool GaeactorHubManager::___prepare_axns___(const QJsonObject& scriptjsobj, QStringList &errors)
{
    bool bok = false;
    if(m_pActionScript)
    {
        m_pActionScript->from_json(scriptjsobj);
        m_pActionScript->init();
        ___script_init_share_variable__(m_pActionScript);
        ___script_init_share_function__(m_pActionScript);
        m_pActionScript->update_vardef_defaults();
        bok = m_pActionScript->engage(nullptr, errors);
    }
    return bok;
}

bool GaeactorHubManager::___prepare_oodas___(const QJsonObject &scriptjsobj, QStringList &errors)
{
    bool bok = false;
    if(m_pOODAScript)
    {
        m_pOODAScript->from_json(scriptjsobj);
        m_pOODAScript->init();
        ___script_init_share_variable__(m_pOODAScript);
        ___script_init_share_function__(m_pOODAScript);
        bok = m_pOODAScript->engage(nullptr, errors);
    }
    return bok;
}

void GaeactorHubManager::sendMessage(const QString &msg)
{
    if(m_logWbs)
    {
        m_logWbs->SendTextMessage(msg);
    }
}

void GaeactorHubManager::setGaeactorRunning(bool bRunning)
{
    if (bRunning)
    {
        QStringList args;
        args<<SettingsConfig::getInstance().groupname();
        args<<SettingsConfig::getInstance().gaeactor_cfg().m_localip;
        args<<QString::number(SettingsConfig::getInstance().gaeactor_cfg().m_hub_http_port);
        args<<QString::number(SettingsConfig::getInstance().gaeactor_cfg().m_hub_websocketport);
        args<<QString::number(SettingsConfig::getInstance().gaeactor_cfg().m_heartbeatwebsocketport);
        args<<QString::number(SettingsConfig::getInstance().gaeactor_cfg().m_hub_manager_websocketport);
        args<<SettingsConfig::getInstance().redis_cfg().redis_ip_str;
        args<<QString::number(SettingsConfig::getInstance().redis_cfg().redis_port);
        args<<SettingsConfig::getInstance().redis_cfg().m_psswd_str;
        args<<SettingsConfig::getInstance().get_base_log_dir();
        runningmode::RunningModeConfig::getInstance().restart_process("gaeactor-hub", args);
        // MPAR-Service and sar_runtime are owned by the group startup script.
        // Restarting them here creates duplicate detached processes during live runs.
    }
    else
    {
        runningmode::RunningModeConfig::getInstance().kill_process("gaeactor-hub");
        runningmode::RunningModeConfig::getInstance().kill_process("MPAR-Service");
        runningmode::RunningModeConfig::getInstance().kill_process("sar_runtime");
    }
}

void GaeactorHubManager::setRunningSim(bool bRunning)
{
    /*

    Code Anchor: sHPgh3VAh3

    */
    ReviewManager::getInstance().setRecordRunning(bRunning);

    /*

    Code Anchor: ccdZYlCQHP

    */
    setGaeactorRunning(bRunning);
}

void GaeactorHubManager::enqueue_runtime_ctrl(const QJsonObject &obj)
{
    emit deal_sim_ctrl_sig(obj);
}


void GaeactorHubManager::deal_sim_ctrl_slot(const QJsonObject &obj)
{
    if(obj.contains("ctrltype") && obj.contains("ctrlparam") && obj.value("ctrltype").isString() && obj.value("ctrlparam").isString())
    {
        auto ctrltype = obj.value("ctrltype").toString();
        auto ctrlparam = obj.value("ctrlparam").toString();
        QString simid;
        if(obj.contains("simid") && obj.value("simid").isString())
        {
            simid = obj.value("simid").toString();
        }
        deal_runtime(ctrltype, ctrlparam, simid);
    }
}

void GaeactorHubManager::deal_sim_review_ctrl_slot(const QJsonObject &obj)
{

    ReviewManager::getInstance().deal_sim_review_ctrl_slot(obj);
}

void GaeactorHubManager::deal_sim_review_slot(const QJsonObject &obj)
{
    ReviewManager::getInstance().deal_sim_review_slot(obj);
}

void GaeactorHubManager::deal_record_ctrl_slot(const QJsonObject &obj)
{
    ReviewManager::getInstance().deal_record_ctrl_slot(obj);
}


void GaeactorHubManager::environment_init_succeed_slot()
{
    ReviewManager::getInstance().environment_init_succeed_slot();
}

QString GaeactorHubManager::deal_runtime(const QString &ctrltype, const QString &ctrlparam, const QString &simid)
{
    QString retstr="failed";
    auto execute_running_speed=[](const QJsonObject &jsobj,std::string &response)->bool
    {
        auto jsonstr = SettingsConfig::getInstance().json_object_to_string(jsobj).toStdString();
        QString url = buildHubControlUrl(SettingsConfig::getInstance().gaeactor_cfg().m_executerunningspeedurlstr);
        return HttpClientInstance::getInstance().httpPost(url.toStdString(), jsonstr, response, kHubControlHttpTimeoutSeconds);
    };
    if(ctrltype == "prgctrl")
    {
        double speed = ctrlparam.toDouble();
        if(speed >= MIN_SPEED_FREQ && speed <= MAX_SPEED_FREQ)
        {
            m_speed = speed;
            QJsonObject jsobj;
            jsobj.insert("ctrltype",ctrltype);
            jsobj.insert("speed", m_speed);
            jsobj.insert("ctrlparam", "prgctrl");
            std::string response;
            if (!execute_running_speed(jsobj,response))
            {
                std::cout << "http error" << std::endl;
            }
            ReviewManager::getInstance().calc_heartbeat_second(m_speed);

            retstr = SettingsConfig::getInstance().string_to_json_object(QString::fromStdString(response)).value("stepinterval").toString();
        }
        else
        {
            retstr = QString("failed over range %1 - %2").arg(MIN_SPEED_FREQ).arg(MAX_SPEED_FREQ);
        }
    }
    else if(ctrltype == "stepintervalctrl")
    {
        m_stepinterval = ctrlparam.toULongLong();
//        if(setpval >= 1.0 && speed <= 100.0)
        {
            QJsonObject jsobj;
            jsobj.insert("ctrltype",ctrltype);
            jsobj.insert("stepinterval", QString::number(m_stepinterval));
            jsobj.insert("ctrlparam", "stepintervalctrl");
            std::string response;
            if (!execute_running_speed(jsobj,response))
            {
                std::cout << "http error" << std::endl;
            }
            retstr = SettingsConfig::getInstance().string_to_json_object(QString::fromStdString(response)).value("stepinterval").toString();
        }
    }
    else if(ctrltype == "processctrl")
    {
        m_ctrlparam = ctrlparam;
        if("start" == ctrlparam)
        {
            QStringList running_info = simid.split("-");
            QString running_id;
            QString running_name="N/A";
            if(running_info.size()>=1)
            {
                running_id = running_info.at(0);
            }
            if(running_info.size()>=2)
            {
                running_name = running_info.at(1);
            }
            m_simname = simid;
            m_bGaeactor_connected = false;
            reset_process(true,running_id);
            /*
            
             Code Anchor: sHPgh3VAh3
            
             */
            setRunningSim(true);
            {
                QString dir_path = QString("%1/siminfo.json").arg(SettingsConfig::getInstance().get_base_log_dir());
                QJsonObject jsdata;
                jsdata.insert("simname",running_name);
                aos::AosKernelCommon::write_json_file_object(dir_path, jsdata);
            }
            retstr="successed";
        }
        if("pause" == ctrlparam)
        {
            QJsonObject jsobj;
            jsobj.insert("ctrltype",ctrltype);
            jsobj.insert("speed", 0.0);
            jsobj.insert("ctrlparam", "pause");
            std::string response;
            if (!execute_running_speed(jsobj,response))
            {
                std::cout << "http error" << std::endl;
            }
            retstr = SettingsConfig::getInstance().string_to_json_object(QString::fromStdString(response)).value("stepinterval").toString();
        }

        if("resume" == ctrlparam)
        {
            QJsonObject jsobj;
            jsobj.insert("ctrltype",ctrltype);
            jsobj.insert("speed", 0.0);
            jsobj.insert("ctrlparam", "resume");
            std::string response;
            if (!execute_running_speed(jsobj,response))
            {
                std::cout << "http error" << std::endl;
            }
            retstr = SettingsConfig::getInstance().string_to_json_object(QString::fromStdString(response)).value("stepinterval").toString();
        }

        if("stop" == ctrlparam)
        {
            QJsonObject jsobj;
            jsobj.insert("ctrltype",ctrltype);
            jsobj.insert("speed", 0.0);
            jsobj.insert("ctrlparam", "stop");
            std::string response;
            if (!execute_running_speed(jsobj,response))
            {
                std::cout << "http error" << std::endl;
            }
            setRunningSim(false);

            int pos = simid.indexOf("_");
            QString running_id = simid;
            QString running_name;
            if(pos != -1)
            {
                running_id = simid.mid(0, pos);
                running_name = simid.mid(pos,simid.size() - pos);
            }
            reset_process(false,running_id);
            retstr = SettingsConfig::getInstance().string_to_json_object(QString::fromStdString(response)).value("stepinterval").toString();
        }
    }
    std::cout<<"set status "<<retstr.toStdString()<<std::endl;
    return retstr;
}

void GaeactorHubManager::deal_receive_data_callback(const COMM_CHANNEL_INFO &channelinfo, const std::string &pdata)
{
    QString val = QString::fromStdString(pdata);
    QJsonObject jsonobj = aos::AosKernelCommon::string_to_json_object(val);
    auto infotype = jsonobj.value("infotype").toString();
    auto operatetype = jsonobj.value("operatetype").toBool();
    if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_SENSORCLUSTERSERVICE_SETS_CHANGED_STR))
    {
        if((infotype == "sensorclusterservice_update"))
        {
            if(operatetype)
            {
                m_group_status |= E_GROUP_STATUS_SENSORCLUSTERSERVICE_READY;
            }
            else
            {
                m_group_status &= ~E_GROUP_STATUS_SENSORCLUSTERSERVICE_READY;
            }
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMCLUSTERSERVICE_SETS_CHANGED_STR))
    {
        if((infotype == "commclusterservice_update"))
        {
            if(operatetype)
            {
                m_group_status |= E_GROUP_STATUS_COMMCLUSTERSERVICE_READY;
            }
            else
            {
                m_group_status &= ~E_GROUP_STATUS_COMMCLUSTERSERVICE_READY;
            }
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COMMPHYSICALLAYERSERVICE_SETS_CHANGED_STR))
    {
        if((infotype == "commphysicallayerservice_update"))
        {
            if(operatetype)
            {
                m_group_status |= E_GROUP_STATUS_COMMPHYSICSLAYERSERVICE_READY;
            }
            else
            {
                m_group_status &= ~E_GROUP_STATUS_COMMPHYSICSLAYERSERVICE_READY;
            }
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_COGNITIVECLUSTERSERVICE_SETS_CHANGED_STR))
    {
        if((infotype == "cognitiveclusterservice_update"))
        {
            if(operatetype)
            {
                m_group_status |= E_GROUP_STATUS_COGNITIVECLUSTERSERVICE_READY;
            }
            else
            {
                m_group_status &= ~E_GROUP_STATUS_COGNITIVECLUSTERSERVICE_READY;
            }
        }
    }
    else if(channelinfo.m_topic == SettingsConfig::getInstance().getTopicChannelFormat(ECAL_CHANNEL_AGEACTORHUB_SETS_CHANGED_STR))
    {
        if(infotype == "gaeactorhub_update")
        {
            if(operatetype)
            {
                m_group_status |= E_GROUP_STATUS_GAEACTORHUB_READY;
            }
            else
            {
                m_group_status &= ~E_GROUP_STATUS_GAEACTORHUB_READY;
            }
        }
        else if(infotype == "gaeactorhub_starting")
        {
            auto msg = jsonobj.value("msg").toString();
            if(msg == "environment_init" && !m_bGaeactor_connected)
            {
                m_bGaeactor_connected = true;
                std::cout<<" gaeactor_hub connecting "<<pdata<<"\n";
                //reset_process();
                {
                    QJsonObject json;
                    json.insert("title", "environment");
                    json.insert("flight",msg);
                    json.insert("reson", msg);
                    json.insert("type", "runtime");
                    json.insert("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
                    if (m_logWbs)
                    {
                        m_logWbs->SendTextMessage(aos::AosKernelCommon::json_object_to_string(json));
                    }

                }
                msg+="_succeed";
                {
                    QJsonObject json;
                    json.insert("title", "environment");
                    json.insert("flight",msg);
                    json.insert("reson", msg);
                    json.insert("type", "runtime");
                    json.insert("timestamp", QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss"));
                    if (m_logWbs)
                    {
                        m_logWbs->SendTextMessage(aos::AosKernelCommon::json_object_to_string(json));
                    }
                }
                gaeactorcomm::GaeactorComm::getInstance().sendData(m_publish_process_status, val.toStdString());

                emit environment_init_succeed_sig();
                // Environment readiness is not a running simulation. Recording is
                // started by setRunningSim(true) and stopped by setRunningSim(false).
#if 0
                {
                    QJsonObject jsobjtmp;
                    jsobjtmp.insert("speed", m_speed);
                    jsobjtmp.insert("ctrlparam", "prgctrl");
                    if (!HttpClientInstance::getInstance().execute_running_speed(jsobjtmp))
                    {
                        std::cout << "http error" << std::endl;
                    }
                }

                {
                    QJsonObject jsobjtmp;
                    jsobjtmp.insert("stepinterval", QString::number(m_stepinterval));
                    jsobjtmp.insert("ctrlparam", "stepintervalctrl");
                    if (!HttpClientInstance::getInstance().execute_running_speed(jsobjtmp))
                    {
                        std::cout << "http error" << std::endl;
                    }
                }
#endif
            }
        }
        else if(infotype == "gaeactorhub_update_entering")
        {
//            m_group_status = E_GROUP_STATUS_GAEACTORHUB_FINISHED;
        }
        else if(infotype == "gaeactorhub_update_exiting")
        {
            m_group_status = E_GROUP_STATUS_GAEACTORHUB_FINISHED;
        }
    }
}

QString GaeactorHubManager::simname() const
{
    return m_simname;
}


UINT64 GaeactorHubManager::stepinterval() const
{
    return m_stepinterval;
}

void GaeactorHubManager::setGroup_status(UINT32 newGroup_status,bool bAdd /*= true*/)
{
    if(bAdd)
    {
        m_group_status |= newGroup_status;
    }
    else
    {
        m_group_status &= ~newGroup_status;
    }
}

UINT32 GaeactorHubManager::group_status() const
{
    return m_group_status;
}

QString GaeactorHubManager::ctrlparam() const
{
    return m_ctrlparam;
}

double GaeactorHubManager::speed() const
{
    return m_speed;
}
}
