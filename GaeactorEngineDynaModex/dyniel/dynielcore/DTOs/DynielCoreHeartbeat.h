#ifndef DYNIELCOREHEARTBEAT_H
#define DYNIELCOREHEARTBEAT_H

#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"

class  DYNIELCORE_EXPORT DynielCoreHeartbeat : public DynielCoreDTOBase
{
public:
    DynielCoreHeartbeat();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

};

#endif // DYNIELCOREHEARTBEAT_H
