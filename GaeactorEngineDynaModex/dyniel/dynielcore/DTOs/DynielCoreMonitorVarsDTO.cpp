#include "DynielCoreMonitorVarsDTO.h"

DynielCoreMonitorVarsDTO::DynielCoreMonitorVarsDTO()
    : DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_VARPLAY)
{

}

void DynielCoreMonitorVarsDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
    this->mvja   = jo["mvja"].toArray();
}

QJsonObject DynielCoreMonitorVarsDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    jo.insert("mvja", this->mvja);

    return jo;
}

DynielCoreMonitorVarsPlayDTO::DynielCoreMonitorVarsPlayDTO()
    : DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_VARPLAY)
{

}


void DynielCoreMonitorVarsPlayDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
    this->mplayvalues   = jo["mplays"].toObject();
}

QJsonObject DynielCoreMonitorVarsPlayDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    jo.insert("mplays", this->mplayvalues);

    return jo;
}
