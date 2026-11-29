
#ifndef USING_COMMCLUSTERSERVICE_EXPORT_LIB

#include "comm_cluster_service_manager.h"
#include <QCoreApplication>

#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif
#include "settingsconfig.h"
#include "runningmodeconfig.h"
#include "easy/profiler.h"
#include "loghelper.h"
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    log_service::LogHelper::instance("commclusterservice")->initLog("commclusterservice");

#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("commclusterservice");
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif

    QString groupname="default";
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
        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = app.arguments().at(2);
        redis_cfg.redis_port = app.arguments().at(3).toUShort();
        redis_cfg.m_psswd_str = app.arguments().at(4);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);
    }
    break;
    default:
        break;
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    if (runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        RedisManager::getInstance().loadConnectCfgToInit();
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(SettingsConfig::getInstance().getCommserviceName().c_str());
    auto get_redis_base_log_dir_channel=[]()
    {
        return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
    };
    std::string redis_base_log_dir;
    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),redis_base_log_dir) && !redis_base_log_dir.empty())
    {
        SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
    }


    profiler::startListen(36340);
    commclusterservice::CommClusterServiceManager _commclustermanager;
    _commclustermanager.init();
    _commclustermanager.run();
    _commclustermanager.deal_status_to_gaeactor_hub_manager();
    return app.exec();
}
#endif




