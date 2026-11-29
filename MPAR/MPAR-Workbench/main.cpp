#include "MainWindowMPARWorkbench.h"

#include "settingsconfig.h"
#include "gaeactor_comm_interface.h"
#include <QApplication>
#include <QFile>
#include <QTextStream>
#include <armadillo>
#include "loghelper.h"
class MPARWorkbenchApplication : public QApplication
{
public:
    MPARWorkbenchApplication(int& argc, char** argv)
        : QApplication(argc, argv)
    {
        {
            QFile f(":/common_style/style.qss");
            if (!f.exists())
            {
                printf("Unable to set stylesheet, file not found\n");
            }
            else
            {
                f.open(QFile::ReadOnly | QFile::Text);
                QTextStream ts(&f);
                setStyleSheet(ts.readAll());
            }
        }
    }
    ~MPARWorkbenchApplication(){}

public:
    virtual bool notify(QObject * receiver, QEvent * event)
    {
        return QApplication::notify( receiver, event );
    }
};


int main(int argc, char *argv[])
{
    MPARWorkbenchApplication a(argc, argv);


    log_service::LogHelper::instance("MPAR-Workbench")->initLog("MPAR-Workbench");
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

    MainWindowMPARWorkbench w;
    w.show();
    return a.exec();
}
