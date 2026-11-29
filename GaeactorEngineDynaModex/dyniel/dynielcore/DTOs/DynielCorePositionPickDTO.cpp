#include "DynielCorePositionPickDTO.h"

DynielCorePositionPickDTO::DynielCorePositionPickDTO()
: DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_PICKPOS)
{

}

void DynielCorePositionPickDTO::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);

    this->tgtlon = jo["tgtlon"].toDouble();
    this->tgtlat = jo["tgtlat"].toDouble();
    this->tgthgt = jo["tgthgt"].toDouble();

    this->mvja   = jo["mvja"].toArray();
}

QJsonObject DynielCorePositionPickDTO::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();

    jo.insert("tgtlon", this->tgtlon);
    jo.insert("tgtlat", this->tgtlat);
    jo.insert("tgthgt", this->tgthgt);
    jo.insert("mvja", this->mvja);
    
    return jo;
}
