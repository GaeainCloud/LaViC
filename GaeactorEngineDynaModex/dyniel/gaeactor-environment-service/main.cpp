#include <QCoreApplication>
#include "src/EnvironmentService.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // 环境服务进程入口：初始化服务并启动本地IPC
    const QString groupName = a.arguments().value(1).trimmed();
    const QString serverName = groupName.isEmpty()
        ? QString()
        : QStringLiteral("gaeactor-env-svc-%1").arg(groupName);
    EnvironmentService service;
    service.start(serverName);

    // 进入事件循环

    return a.exec();
}
