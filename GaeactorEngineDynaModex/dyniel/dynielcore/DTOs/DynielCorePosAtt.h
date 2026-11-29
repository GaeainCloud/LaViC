#ifndef DYNIELCOREPOSATT_H
#define DYNIELCOREPOSATT_H


#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"

class DYNIELCORE_EXPORT DynielCorePosAtt : public DynielCoreDTOBase
{
public:
    DynielCorePosAtt();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

public:

    double longitude;
    double latitude;
    double height;

    double roll;
    double pitch;
    double azimuth;

    bool ok = false;
};

#endif // DYNIELCOREPOSATT_H
