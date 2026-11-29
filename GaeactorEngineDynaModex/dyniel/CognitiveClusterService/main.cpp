#ifndef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
#include <QCoreApplication>
#include "CognitiveClusterServiceManager.h"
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
    // 针对每一个开启了情报板的Agent实例，可以实例化其中的识别CognitiveCluster插件，这些插件会在运行时不断地更新情报认知信息；

    // 这里需要跟SensorCluster配合
    // 1. 遍历当前进程置顶的aid的列表，进而遍历aid下的所有场域和感知域，遍历这些场域感知域发现的所有的target-id列表，然后
    //    SensorCluster不同的传感器，会将一些目标信息卸载到分布式域表5中,遍历这些目标列表
    // 2. 根据分布式域表的信息CognitiveCluster插件会不断分析得到一些细节的目标信息
    //    并根据特征信息判断敌我识别的基础结果
    // 3. 得到基础结果后，可以给出初步的敌我识别判断
    //
    // 4. 这个服务CognitiveClusterService是OODA判断环中的OD环节(亦即目标的初始化识别环节)
    //   更新OODA中的OD环节信息到OODA态势库


#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("CognitiveClusterService");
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
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE
                                        );
#else

        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_IFFCODE_SUBSCRIBE |
                                        E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE|
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH
                                        );
#endif
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif
    }
    profiler::startListen(36367);
    cognitiveclusterservice::CognitiveClusterServiceManager _cognitiveclustermanager;
    _cognitiveclustermanager.init();
    _cognitiveclustermanager.run();
    _cognitiveclustermanager.deal_status_to_gaeactor_hub_manager();

    return app.exec();
}
#endif
