#include "DynielCoreDTOBase.h"

DynielCoreDTOBase::DynielCoreDTOBase(DynielCoreDTOCommandType cmdtype) : cmdtype(cmdtype)
{
}

void DynielCoreDTOBase::from_json(const QJsonObject &jo)
{
    this->cmdtype = static_cast<DynielCoreDTOCommandType>(jo["cmdtype"].toInt());
}

QJsonObject DynielCoreDTOBase::to_json()
{
    QJsonObject jo;
    jo["cmdtype"] = static_cast<int>(this->cmdtype);
    return jo;
}
