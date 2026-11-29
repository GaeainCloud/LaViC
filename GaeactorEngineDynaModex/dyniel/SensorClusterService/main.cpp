#ifndef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
#include <QCoreApplication>
#include "sensor_cluster_service_manager.h"

#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif
#include "./src/OriginalDateTime.h"

#include "easy/profiler.h"
#include "settingsconfig.h"
#include "GaeaComm.h"
#include "runningmodeconfig.h"
#include "loghelper.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    log_service::LogHelper::instance("sensorclusterservice")->initLog("sensorclusterservice");
#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("sensorclusterservice");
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
        std::stringstream ss;
        ss<<SettingsConfig::getInstance().getCommserviceName()<<" get from redis update base_log_dir "<<redis_base_log_dir<<"\n";
        TRACE_LOG_PRINT_EX2(ss);
        std::cout<<ss.str();
        SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
    }

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
#ifdef USING_ECAL_SUB_WITH_ECAL_PUB
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH
                                        );
#else

        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_IFFCODE_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE
                                        );
#endif
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif
    }
    profiler::startListen(36368);
    sensorclusterservice::SensorClusterServiceManager _sensorclustermanager;
    _sensorclustermanager.init();
    _sensorclustermanager.run();
    _sensorclustermanager.deal_status_to_gaeactor_hub_manager();
    return app.exec();
}
#endif




