#ifndef DYNIELCOREINITDTO_H
#define DYNIELCOREINITDTO_H

#include "builtin_typeid_types.h"
#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"
#include "DynielCoreDTOGlobals.h"

#include <QJsonArray>


class DYNIELCORE_EXPORT DynielCoreInitDTO : public DynielCoreDTOBase
{
public:
    DynielCoreInitDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

public:

    QString dyn_core_path;
    QJsonArray mvja;


};

#endif // DYNIELCOREINITDTO_H
