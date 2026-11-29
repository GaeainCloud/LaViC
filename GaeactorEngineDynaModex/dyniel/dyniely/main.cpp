#include <iostream>
#include "DynielCore.h"
#include "DynielMssn.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QDebug>

enum class IndexType {
    Unknown,
    Block,
    Model,
    Signal,
    State,
    RootInput
};

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // reading the same config file as the dynielx
    // load the simulink model as the small close
    // loop control logics

    dynmssn::DynielMssn dmsn(&app);
    dmsn.init(nullptr);

    //dc.terminate();
    return app.exec();
}
