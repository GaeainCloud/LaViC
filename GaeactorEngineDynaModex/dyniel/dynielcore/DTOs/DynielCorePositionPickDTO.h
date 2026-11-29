#ifndef DYNIELCOREPOSITIONPICKDTO_H
#define DYNIELCOREPOSITIONPICKDTO_H

#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"
#include <QJsonArray>

class DYNIELCORE_EXPORT DynielCorePositionPickDTO : public DynielCoreDTOBase
{
public:
    DynielCorePositionPickDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

    double tgtlon;
    double tgtlat;
    double tgthgt;
    QJsonArray mvja;
};

#endif // DYNIELCOREPOSITIONPICKDTO_H
