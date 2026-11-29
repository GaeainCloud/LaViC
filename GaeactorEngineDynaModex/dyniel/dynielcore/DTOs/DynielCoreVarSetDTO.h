#ifndef DYNIELCOREVARSETDTO_H
#define DYNIELCOREVARSETDTO_H

#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"
#include <QJsonArray>

class DYNIELCORE_EXPORT DynielCoreVarSetDTO : public DynielCoreDTOBase
{
public:
    DynielCoreVarSetDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

    QJsonArray mvja;

};

#endif // DYNIELCOREVARSETDTO_H
