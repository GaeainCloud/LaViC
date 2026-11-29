#include "DynielCoreStopDTO.h"

DynielCoreStopDTO::DynielCoreStopDTO()
: DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_STOP)
{

}

void DynielCoreStopDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
}

QJsonObject DynielCoreStopDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    return jo;
}
