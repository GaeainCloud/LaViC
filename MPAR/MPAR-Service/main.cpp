#include "MPARMainService.h"
#include "settingsconfig.h"
#include "gaeactor_comm_interface.h"
#include <QCoreApplication>
#include "loghelper.h"
int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    log_service::LogHelper::instance("MPAR-Service")->initLog("MPAR-Service");
#if 0
    QString groupname ="default";
    QString commservicename = QCoreApplication::applicationName();
    commservicename += "_"+groupname;

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(commservicename.toStdString().c_str());
#else

    QString groupname="default";
    switch (argc)
    {
    case 2:
    {
        groupname = a.arguments().at(1);
    }
    break;
    default:
        break;
    }

    SettingsConfig::getInstance().setGroupname(groupname);
    gaeactorcomm::GaeactorComm::getInstance().init(SettingsConfig::getInstance().getCommserviceName().c_str());
#endif

    // UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_SUBSCRIBE |
    //                                 E_TRANS_MSG_TYPE_UPDATEAGENTINFO_SUBSCRIBE|
    //                                 E_TRANS_MSG_TYPE_UPDATEAGENTLOCATION_SUBSCRIBE|
    //                                 E_TRANS_MSG_TYPE_SIMPARAMS_SUBSCRIBE |
    //                                 E_TRANS_MSG_TYPE_IFFCODE_PUBLISH |
    //                                 E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH  |
    //                                 E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH |
    //                                 E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH  |
    //                                 E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_SUBSCRIBE
    //                                 );

    MPARMainService mpar_service;
    mpar_service.init_service();
    mpar_service.start_service();
    // Set up code that uses the Qt event loop here.
    // Call a.quit() or a.exit() to quit the application.
    // A not very useful example would be including
    // #include <QTimer>
    // near the top of the file and calling
    // QTimer::singleShot(5000, &a, &QCoreApplication::quit);
    // which quits the application after 5 seconds.

    // If you do not need a running Qt event loop, remove the call
    // to a.exec() or use the Non-Qt Plain C++ Application template.

    return a.exec();
}
