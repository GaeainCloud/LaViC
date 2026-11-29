#include "gaeactor-process-monitor.h"

#ifdef _MSC_VER
#include "crashhelper.h"
#include <windows.h>
#endif
#include <QCoreApplication>

#include "loghelper.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
//#define  TEST
#ifdef TEST
#include "DataBaseSaveManager.h"
#endif
#include "TaskFlowManager.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
#ifdef Q_OS_WIN32
    // dump
    gaeactor_dump::CrashDumpHelper::setDump("gaeactor-process-monitor");
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif
    QString groupname="default";
    switch (argc)
    {
    case 7:
    {
        groupname = a.arguments().at(1);
        QString _localip = a.arguments().at(2);
        QString http_port = a.arguments().at(3);

        SettingsConfig::getInstance().set_localip(_localip);
        SettingsConfig::getInstance().set_gaeactorprocess_monitor_http_port(http_port.toUShort());

        SettingsConfig::REDIS_CFG redis_cfg;
        redis_cfg.redis_ip_str = a.arguments().at(4);
        redis_cfg.redis_port = a.arguments().at(5).toUShort();
        redis_cfg.m_psswd_str = a.arguments().at(6);
        SettingsConfig::getInstance().update_redis_cfg(redis_cfg);
    }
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
    
    
    geactorprocessmonitor::TaskFlowManager::getInstance().start();

#ifndef TEST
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
    geactorprocessmonitor::GaeactorProcessMonitor::getInstance().init();
#else

    SettingsConfig::getInstance().updateLogDir("gaeactor-process-monitor");
//    //获取总发射次数
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_count("SWT","Launch");
//    //获取发射时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_timestamp("SWT","Launch");
//    //获取命中次数
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_count("SWT","ExplodeWorking");
//    //获取命中时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_timestamp("SWT","ExplodeWorking");
//    //获取干扰后超过航程的个数 干扰机对sm3进行干扰压制后，并且导致sm3没有与df15发生爆炸结束
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_count("SWT","LifeSpanInvalidStopStepClearRes");
//    //获取不同目标的拦截次数 干扰机装备分类为 SWQ
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_ooda_count("SWQ",QStringList()<<"d_handletarget"<<"a_suppress"<<"a_interfere");
//    //查询所有发现 移除 时间记录 ，并计算 单次的 移除事件与发现事件的时间差【即该段被照射的时间】 AQM 为 卫星 的装备分类码 SWT 为 发射车 的装备分类码 探测感知域  fbb_usage = 8
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_times("AQM","SWT",8);
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_totaltime("AQM","SWT",8);
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("AQM","SWT",8);

//    //获取df15发射时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_timestamp("DDD","Launch");
//    //阿利伯克首次发现df15 MMM为 阿利伯克的装备分类码，需按实际替换 DDD为 DF 的装备分类码，需按实际替换 探测感知域  fbb_usage = 8
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("MMM","DDD",8);
//    //相控阵雷达预警时间T3：从df15发射，到阿利伯克上的相控阵雷达发现了df15的时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_index_time_with_action("MMM","DDD",8,"DDD","Launch");

//    //决策时间T4：从发现了df15的时间，到第一个sm3发射出去的时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_index_time_with_ooda("MMM","DDD",8,"SWT","d_handletarget");
//    //决策时间T4：从发现了df15的时间，到第一个sm3发射出去的时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_index_time_with_action("MMM","DDD",8,"SWT","Launch");
//    //反导时间T5：从第一个sm3发射出去的时间，到sm3与df15爆炸的时间
//    //获取sm3发射时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_timestamp("SWT","Launch");
//    //获取sm3爆照是时间
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_target_agent_action_timestamp("SWT","ExplodeWorking");

//    //sm3发射 - sm3爆炸时间差
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_action_action_intervaltime("SWT","ExplodeWorking","SWT","Launch");
//    /*
//    目标探测时间T1：红方预警机首次探测到蓝方SM-3拦截弹的时间
//    AQM为 预警机的装备分类码，需按实际替换
//    SWT为 SM-3 的装备分类码，需按实际替换
//    探测感知域  fbb_usage = 8
//    */
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("AQM","SWT",8);
//    /*
//    指令传递与决策时间T2：从红方预警机传达给红方干扰机，干扰机开始压制的时间
//    预警机 探测时间
//    红方预警机首次探测到蓝方SM-3拦截弹的时间
//    AQM为 预警机的装备分类码，需按实际替换
//    SWT为 SM-3 的装备分类码，需按实际替换
//    探测感知域  fbb_usage = 8
//    */
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("AQM","SWT",8);
//    //开始压制
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_ooda_index("SWQ",QStringList()<<"d_handletarget"<<"a_suppress");

//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime("SWQ", QStringList()<<"d_handletarget"<<"a_suppress"<<"a_interfere","AQM","SWT",8);
//    //反导时间T3：从开始压制的时间，直到sm3自爆
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_ooda_action_intervaltime("SWQ", QStringList()<<"d_handletarget"<<"a_suppress"<<"a_interfere","SWT","LifeSpanInvalidStopStepClearRes");
//    //雷达探测时间：相控阵雷达首次探测到df15的时刻
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("MMM","DDD",8);
//    //拦截弹发射时间：第一个sm3发射出去（有经纬度变化）的时刻
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detectevent_action_intervaltime("MMM","DDD",8,"SWT","Launch");
//    /*
//    预警机 探测时间
//    红方预警机首次探测到蓝方SM-3拦截弹的时间
//    AQM为 预警机的装备分类码，需按实际替换
//    SWT为 SM-3 的装备分类码，需按实际替换
//    探测感知域  fbb_usage = 8
//    */
//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_detect_time_index("AQM","SWT",8);


//    geactorprocessmonitor::DataBaseSaveManager::getInstance().sql_exec_get_ooda_detectevent_intervaltime("SWQ", QStringList()<<"a_suppress"<<"a_interfere","AQM","SWT",8);

#endif
    return a.exec();
}
