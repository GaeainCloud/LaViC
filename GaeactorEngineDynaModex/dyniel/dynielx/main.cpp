#include <iostream>
#include "DynielCore.h"
#include "DynielMssn.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QHash>
#include <QDebug>
#include "DynielConfigs.h"
#include "DynielMssnCommon.h"
#include "AosKernelCommon.h"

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
    // dynielx --entity sample1
    if (argc != 3) {
        std::cout << "running command format: dynielx --entity sample1" << std::endl;
        return 0;
    } else {
        dynmssn::DynielMssn dmsn(&app);

        auto entity_name = QString(argv[2]);
        auto entity_jsonpath = QString("%1/entitycfgs/%2.silio.json")
                               .arg(qApp->applicationDirPath())
                               .arg(entity_name);
        auto entity_json = aos::AosKernelCommon::read_json_file_object(entity_jsonpath);
        dyncfgs::DynielConfigs dcfg;
        dcfg.from_json(entity_json);

        dmsn.init(&dcfg);
        return app.exec();
    }
}
