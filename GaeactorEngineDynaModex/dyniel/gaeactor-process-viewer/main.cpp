#include "mainwindow.h"

#include <QApplication>

#include "loghelper.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QString groupname="default";
    switch (argc)
    {
    case 2:
    {
        groupname = a.arguments().at(1);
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
//    auto get_redis_base_log_dir_channel=[]()
//    {
//        return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
//    };
//    std::string redis_base_log_dir;
//    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),redis_base_log_dir) && !redis_base_log_dir.empty())
//    {
//        std::stringstream ss;
//        ss<<SettingsConfig::getInstance().getCommserviceName()<<" get from redis update base_log_dir "<<redis_base_log_dir<<"\n";
//        TRACE_LOG_PRINT_EX2(ss);
//        std::cout<<ss.str();
//        SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
//    }
    MainWindow w;
    w.setWindowTitle("Data Viewer");
    w.show();
    return a.exec();
}
