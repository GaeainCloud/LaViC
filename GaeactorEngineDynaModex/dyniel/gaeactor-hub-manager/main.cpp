#include <QCoreApplication>

#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif
#include "gaeactor_hub_manager.h"
#include "gaeactor_comm_interface.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
#include "redismanager.h"
#include "ConnectionRedis.h"
#include <sstream>
#include "loghelper.h"
//#include "GaeaComm.h"
#define HTTP_PORT (18088)
#define LOG_WEBSOCKET_PORT (18092)

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("gaeactor_hub_manager");
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif

    // 管理 多个SensorClusters 多个CommClusters 多个GaeactorHubs 之间的资源分配关系
    QString groupname="default";
    /*
    
      CodeAnchor: Y7XWPSqwfJ
    
     */
    switch (argc)
    {
    case 2:
    {
        groupname = app.arguments().at(1);
    }
    break;
    case 5:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_manager_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(websocket_port.toUShort());
    }
    break;
    case 8:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_manager_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(websocket_port.toUShort());

        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = app.arguments().at(5);
        redis_cfg.redis_port = app.arguments().at(6).toUShort();
        redis_cfg.m_psswd_str = app.arguments().at(7);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);
    }
    break;

    case 11:
    {
        groupname = app.arguments().at(1);

        QString _localip = app.arguments().at(2);
        QString http_port = app.arguments().at(3);
        QString websocket_port = app.arguments().at(4);
        QString gaeactor_hub_http_port = app.arguments().at(5);
        QString gaeactor_hub_websocket_port = app.arguments().at(6);
        QString gaeactor_hub_heartbeat_port = app.arguments().at(7);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactor_hub_manager_http_port(http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_manager_websocketport(websocket_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_http_port(gaeactor_hub_http_port.toUShort());
        SettingsConfig::getInstance().set_gaeactor_hub_websocketport(gaeactor_hub_websocket_port.toUShort());
        SettingsConfig::getInstance().set_heartbeat_websocketport(gaeactor_hub_heartbeat_port.toUShort());


        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = app.arguments().at(8);
        redis_cfg.redis_port = app.arguments().at(9).toUShort();
        redis_cfg.m_psswd_str = app.arguments().at(10);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);
    }
    break;
    default:
        break;
    }

    /*

      CodeAnchor: LqQQG3C0Nx

     */
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if (runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        RedisManager::getInstance().loadConnectCfgToInit();
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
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

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(SettingsConfig::getInstance().getCommserviceName().c_str());

    SettingsConfig::getInstance().updateLogDir("00000");
    auto base_log_dir = SettingsConfig::getInstance().get_base_log_dir();
    auto get_redis_base_log_dir_channel=[]()
    {
        return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
    };

    RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),base_log_dir.toStdString());
    RedisManager::getInstance().set_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),base_log_dir.toStdString());
    std::stringstream ss;
    std::cout<<"reset update redis base_log_dir "<<base_log_dir.toStdString()<<"\n";
    TRACE_LOG_PRINT_EX2(ss);
    std::cout<<ss.str();


    /*

      CodeAnchor: s9R6LURsbm

     */
    geactorhubmanager::GaeactorHubManager::getInstance().run();
    return app.exec();
}



