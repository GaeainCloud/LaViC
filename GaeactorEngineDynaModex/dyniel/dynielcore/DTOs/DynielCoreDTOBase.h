#ifndef DYNIELCOREDTOBASE_H
#define DYNIELCOREDTOBASE_H


#include "dynielcore_global.h"
#include "DynielCoreDTOGlobals.h"
#include <QJsonObject>


class  DYNIELCORE_EXPORT DynielCoreDTOBase
{
public:
    DynielCoreDTOBase(DynielCoreDTOCommandType type);

    virtual void from_json(const QJsonObject& jo);
    virtual QJsonObject to_json();

protected:

    DynielCoreDTOCommandType cmdtype;


};

#endif // DYNIELCOREDTOBASE_H
