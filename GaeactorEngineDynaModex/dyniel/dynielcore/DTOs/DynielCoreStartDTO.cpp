#include "DynielCoreStartDTO.h"

DynielCoreStartDTO::DynielCoreStartDTO()
: DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_START)
{

}

void DynielCoreStartDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
}

QJsonObject DynielCoreStartDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    return jo;
}
