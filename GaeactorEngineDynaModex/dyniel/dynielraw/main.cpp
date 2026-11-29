#include <QCoreApplication>
#include <QSharedMemory>

#include "DynielModelSandbox.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // started as single instance application
    // use shared memory to check if the application is already running
    QSharedMemory sharedMemory;
    sharedMemory.setKey("DynielModelSandbox");
    if (!sharedMemory.create(512, QSharedMemory::ReadWrite)) {
        return 0;
    }

    // create the sandbox
    DynielModelSandbox sandbox;
    sandbox.initialize();

    
    return a.exec();
}
