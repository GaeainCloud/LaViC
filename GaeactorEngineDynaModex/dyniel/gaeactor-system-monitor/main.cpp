#include <QCoreApplication>
#include "SystemMonitor.h"



int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    QString groupname="server";
    switch (argc)
    {
    case 2:
    {
        groupname = a.arguments().at(1);
    }
    break;
    }
    SystemMonitor systemmonitor;


    systemmonitor.init(groupname);
    return a.exec();
}

