#include <QCoreApplication>
#include <iostream>
#include "easy/profiler.h"
#include "gaeactor_hub_instance.h"
#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif
#include "configmanager.h"
#include "runningmodeconfig.h"
#include "FrameEngineCore.h"
#include "loghelper.h"
#include "settingsconfig.h"
#include "GaeaComm.h"
#include "./proto/protoc/ProcessTransInfo.pb.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    runningmode::RunningModeConfig::getInstance().load();

    log_service::LogHelper::instance("gaeactor_hub")->initLog("gaeactor_hub");
#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("gaeactor_hub");
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif

//    int ss = sizeof(transentityhexidxpostdata);
//    std::cout<<ss<<std::endl;

//    int s2s = sizeof(transeventdata);
//    std::cout<<s2s<<std::endl;

    profiler::startListen(29362);
    //修改进程优先级
#ifdef _MSC_VER
    SetPriorityClass(GetCurrentProcess(), REALTIME_PRIORITY_CLASS);
#endif

    QString groupname="default";
    QString base_log_dir="";
    // Code Anchor: M4wHk7a8zZ
    switch (argc)
    {
    case 2:
    {
        groupname = app.arguments().at(1);
    }
    break;
    case 7:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);
        QString heartbeat_port = app.arguments().at(5);
        QString gaeactor_hub_manager_websocketport = app.arguments().at(6);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_websocketport(websocket_port.toUShort());
        SettingsConfig::getInstance().set_heartbeat_websocketport(heartbeat_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(gaeactor_hub_manager_websocketport.toUShort());

    }
    break;
    case 10:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);
        QString heartbeat_port = app.arguments().at(5);
        QString gaeactor_hub_manager_websocketport = app.arguments().at(6);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_websocketport(websocket_port.toUShort());
        SettingsConfig::getInstance().set_heartbeat_websocketport(heartbeat_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(gaeactor_hub_manager_websocketport.toUShort());


        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = app.arguments().at(7);
        redis_cfg.redis_port = app.arguments().at(8).toUShort();
        redis_cfg.m_psswd_str = app.arguments().at(9);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);
    }
    break;

    case 11:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);
        QString heartbeat_port = app.arguments().at(5);
        QString gaeactor_hub_manager_websocketport = app.arguments().at(6);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_websocketport(websocket_port.toUShort());
        SettingsConfig::getInstance().set_heartbeat_websocketport(heartbeat_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(gaeactor_hub_manager_websocketport.toUShort());


        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = app.arguments().at(7);
        redis_cfg.redis_port = app.arguments().at(8).toUShort();
        redis_cfg.m_psswd_str = app.arguments().at(9);
        base_log_dir = app.arguments().at(10);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);

    }
    break;
    default:
        break;
    }

    // Code Anchor: o5YqcSexap
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        RedisManager::getInstance().loadConnectCfgToInit();
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    SettingsConfig::getInstance().setGroupname(groupname);

    // Code Anchor: Vzn9DttnEM
    gaeactorcomm::GaeactorComm::getInstance().init(SettingsConfig::getInstance().getCommserviceName().c_str());

    aos::FrameEngineCore::load_engines();
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        auto get_redis_base_log_dir_channel=[]()
        {
            return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
        };
        std::string redis_base_log_dir;
        if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),redis_base_log_dir) && !redis_base_log_dir.empty())
        {
            std::stringstream ss;
            ss<<SettingsConfig::getInstance().getCommserviceName()<<" get from redis update base_log_dir "<<redis_base_log_dir<<"\n";
            TRACE_LOG_PRINT_EX2(ss);
            std::cout<<ss.str();
            SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
        }

        if(!base_log_dir.isEmpty())
        {
            std::stringstream ss;
            ss<<"get from startparams update base_log_dir "<<base_log_dir.toStdString()<<"\n";
            TRACE_LOG_PRINT_EX2(ss);
            std::cout<<ss.str();
            SettingsConfig::getInstance().set_base_log_dir(base_log_dir);
        }

        // Code Anchor: 2VWoYAS2Mk
#ifdef USING_TRANS_BY_ECAL
#ifdef USING_ECAL_SUB_WITH_ECAL_PUB
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH
                                        );
#else
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE |
#endif
                                        E_TRANS_MSG_TYPE_UPDATEAGENTINFO_PUBLISH |
                                        E_TRANS_MSG_TYPE_SIMPARAMS_PUBLISH |
                                        E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATEEDGE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE);
#endif
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif

    }
    // Code Anchor: URC90l1mfx
    geactorhub::GaeactorHubInstance gaeactorhub;
    gaeactorhub.run();
    gaeactorhub.deal_status_to_gaeactor_hub_manager();
    return app.exec();
}

