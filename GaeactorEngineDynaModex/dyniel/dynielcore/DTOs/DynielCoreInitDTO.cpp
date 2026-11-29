#include "DynielCoreInitDTO.h"

DynielCoreInitDTO::DynielCoreInitDTO() 
: DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_INIT)
{

}

void DynielCoreInitDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);
    // load model path
    this->dyn_core_path = jo["dyn_core_path"].toString();
    this->mvja = jo["dyn_mvja"].toArray();
}

QJsonObject DynielCoreInitDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();
    jo["dyn_core_path"] = this->dyn_core_path;
    jo["dyn_mvja"] = this->mvja;
    return jo;
}
