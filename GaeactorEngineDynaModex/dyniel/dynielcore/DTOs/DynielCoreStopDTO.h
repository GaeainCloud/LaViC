#ifndef DynielCoreStopDTO_H
#define DynielCoreStopDTO_H


#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"

class DYNIELCORE_EXPORT DynielCoreStopDTO : public DynielCoreDTOBase
{
public:
    DynielCoreStopDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

public:



};

#endif // DynielCoreStopDTO_H
