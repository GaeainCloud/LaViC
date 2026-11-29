#include <QCoreApplication>
#include "GaeaComm.h"
#include "ConnectionGraph.h"
#include "SensorClusterFactory.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // gaeactor-hub-manager的守护进程
    // 如果gaeactor-hub-manager崩溃，gaeactor-hub-managerd守护进程可以实现gaeactor-hub-manager进程的重启和日志记录等事宜

    return a.exec();
}
