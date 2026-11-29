#ifndef DYNIELCOREMONITORVARSDTO_H
#define DYNIELCOREMONITORVARSDTO_H

#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"
#include <QJsonArray>

class DYNIELCORE_EXPORT DynielCoreMonitorVarsDTO : public DynielCoreDTOBase
{
public:
    DynielCoreMonitorVarsDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

    QJsonArray mvja;
};

class DYNIELCORE_EXPORT DynielCoreMonitorVarsPlayDTO : public DynielCoreDTOBase
{
public:
    DynielCoreMonitorVarsPlayDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

    QJsonObject mplayvalues;
};

#endif // DYNIELCOREMONITORVARSDTO_H
