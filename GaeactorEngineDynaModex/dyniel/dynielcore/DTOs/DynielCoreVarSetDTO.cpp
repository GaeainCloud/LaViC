#include "DynielCoreVarSetDTO.h"

DynielCoreVarSetDTO::DynielCoreVarSetDTO() : DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_VARSET)
{

}

void DynielCoreVarSetDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);

    if (jo.contains("mvja") && jo["mvja"].isArray()) {
        this->mvja = jo["mvja"].toArray();
    }
}

QJsonObject DynielCoreVarSetDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();

    jo["mvja"] = this->mvja;
    
    return jo;
}
