#ifndef DYNIELCOREGLOBALS_H
#define DYNIELCOREGLOBALS_H



#include "builtin_typeid_types.h"
#include <QJsonValue>
#include <QJsonObject>
#include <QString>

#include "dynielcore_global.h"

namespace dyne {

enum DynCoreIndexType {
    Unknown,
    Block,
    Model,
    Signal,
    State,
    RootInput,
    RootOutput
};

enum LocalVarEnum {

    LocalVarLon = 0,
    LocalVarLat = 1,
    LocalVarHgt = 2,
    LocalVarRll = 3,
    LocalVarPch = 4,
    LocalVarAzm = 5

};

struct ModelVariable {
    QString name;
    QString path;
    dyne::DynCoreIndexType dcidxtype;
    BuiltInDTypeId bitype;
    int index;
    QJsonValue value;

    inline void from_json(const QJsonObject& jo) {
        name = jo["name"].toString();
        path = jo["path"].toString();
        dcidxtype = static_cast<DynCoreIndexType>(jo["dcidxtype"].toInt());
        bitype = static_cast<BuiltInDTypeId>(jo["bitype"].toInt());
        index = jo["index"].toInt();
        value = jo["value"];
    }

    inline QJsonObject to_json() const {
        QJsonObject jo;
        jo["name"] = name;
        jo["path"] = path;
        jo["dcidxtype"] = static_cast<int>(dcidxtype);
        jo["bitype"] = static_cast<int>(bitype);
        jo["index"] = index;
        jo["value"] = value;
        return jo;

    }

};

struct DYNIELCORE_EXPORT PlotTimerInterval {

    const double time_interval = 100.0;

};



}

#endif // DYNIELCOREGLOBALS_H
