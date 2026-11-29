#ifndef DynielCoreStartDTO_H
#define DynielCoreStartDTO_H


#include "dynielcore_global.h"
#include "DynielCoreDTOBase.h"

class DYNIELCORE_EXPORT DynielCoreStartDTO : public DynielCoreDTOBase
{
public:
    DynielCoreStartDTO();

    virtual void from_json(const QJsonObject& jo) override;
    virtual QJsonObject to_json() override;

public:



};

#endif // DynielCoreStartDTO_H
