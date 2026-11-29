#ifndef USING_DOCTRINESERVICE_EXPORT_LIB
#include <QCoreApplication>

#include "DoctrineClusterServiceManager.h"
#include "GaeaComm.h"
#include "ConnectionGraph.h"

#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif

#include "easy/profiler.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    //
    // 遍历缓冲区中加载的条令信息，根据态势情况调用执行自动化条令
    // 条令集群服务的重要作用就是自动化闭环OODA反应链
    //
    //
    //
    // 衔接CognitiveClusterService服务的处理，这个模块主要处理条令如何生效的过程
    // 一个条令包括了 谁 执行 什么 动作的基本执行逻辑，是实现OODA闭环，构造DA环节的基础服务
    //
    // 条令执行的过程，主要包括有：
    // 1. 识别目标
    // 2. 判断预案
    // 3. 根据预案条件，形成动作指令反馈会agent执行动作action
    // 4. 一般条令更新后只执行一次，注意确认执行一次后，即使条令判定条件成功，也只执行一次
    // 5. 更新OODA中的DA环节信息到OODA态势库
    //


#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("DoctrineClusterService");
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


    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
#ifdef USING_ECAL_SUB_WITH_ECAL_PUB
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE
                                        );
#else
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_FOLLOWAGENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE  |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_SUBSCRIBE
                                        );
#endif
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif
    }
    profiler::startListen(36469);
    doctrineclusterservice::DoctrineClusterServiceManager _doctrineclustermanager;
    _doctrineclustermanager.init();
    _doctrineclustermanager.run();
    _doctrineclustermanager.deal_status_to_gaeactor_hub_manager();

    return app.exec();
}
#endif
