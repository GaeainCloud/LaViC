#include "DynielCoreHeartbeat.h"

DynielCoreHeartbeat::DynielCoreHeartbeat() : DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_HEARTBEAT)
{

}

void DynielCoreHeartbeat::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
}

QJsonObject DynielCoreHeartbeat::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    return jo;
}
