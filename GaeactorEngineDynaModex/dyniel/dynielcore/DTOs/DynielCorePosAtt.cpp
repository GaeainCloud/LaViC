#include "DynielCorePosAtt.h"

DynielCorePosAtt::DynielCorePosAtt() : DynielCoreDTOBase(DynielCoreDTOCommandType::DYNCORE_DTO_CMD_POSATT)
{

}

void DynielCorePosAtt::from_json(const QJsonObject &jo)
{
    DynielCoreDTOBase::from_json(jo);

    this->longitude = jo["lo"].toDouble();
    this->latitude = jo["la"].toDouble();
    this->height = jo["hgt"].toDouble();

    this->roll = jo["roll"].toDouble();
    this->pitch = jo["pitch"].toDouble();
    this->azimuth = jo["azimuth"].toDouble();

    this->ok = jo["ok"].toBool();


}

QJsonObject DynielCorePosAtt::to_json()
{
    QJsonObject jo = DynielCoreDTOBase::to_json();

    jo["lo"] = this->longitude;
    jo["la"] = this->latitude;
    jo["hgt"] = this->height;

    jo["roll"] = this->roll;
    jo["pitch"] = this->pitch;
    jo["azimuth"] = this->azimuth;

    jo["ok"] = this->ok;

    return jo;
}
