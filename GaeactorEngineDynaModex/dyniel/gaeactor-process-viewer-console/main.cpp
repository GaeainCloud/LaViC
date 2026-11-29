#include "mainwindow.h"

#include <QCoreApplication>
#ifdef defined(Q_OS_LINUX)
#include "ConsoleTable.h"
#include "settingsconfig.h"
#include "runningmodeconfig.h"

#include <ncurses.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <string>
#endif

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

#ifdef defined(Q_OS_LINUX)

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
    auto get_redis_base_log_dir_channel=[]()
    {
        return "gaeactor_hub_manager_"+SettingsConfig::getInstance().getTopicChannelFormat("base_log_dir");
    };
    std::string redis_base_log_dir;
    if(RedisManager::getInstance().get_hash(gaeacomm::ConnectionRedis::get_base_log_dir(),get_redis_base_log_dir_channel(),redis_base_log_dir) && !redis_base_log_dir.empty())
    {
        SettingsConfig::getInstance().set_base_log_dir(QString::fromStdString(redis_base_log_dir));
    }
    initscr(); // 初始化 ncurses
    cbreak(); // 禁用行缓冲
    noecho(); // 禁用回显
    MainWindow*  w = new MainWindow();

    int showTable1 = 0;
    int ch;
    while ((ch = getch()) != 'q') { // æ 'q' é®éåºç¨åº
        if (ch == '0' && showTable1 != 0) {
            showTable1 = 0;
            w->change(showTable1);
        }
        else if (ch == '1' && showTable1 != 1) {
            showTable1 = 1;
            w->change(showTable1);
        }
        else if (ch == '2' && showTable1 != 2) {
            showTable1 = 2;
            w->change(showTable1);
        }
        else if (ch == '3' && showTable1 != 3) {
            showTable1 = 3;
            w->change(showTable1);
        }
        else if (ch == '4' && showTable1 != 4) {
            showTable1 = 4;
            w->change(showTable1);
        }
        else if (ch == '5' && showTable1 != 5) {
            showTable1 = 5;
            w->change(showTable1);
        }
        else if (ch == '6' && showTable1 != 6) {
            showTable1 = 6;
            w->change(showTable1);
        }
        else if (ch == '7' && showTable1 != 7) {
            showTable1 = 7;
            w->change(showTable1);
        }
    }

    if(w)
    {
        delete w;
    }
    endwin();
#endif
    return a.exec();
}
