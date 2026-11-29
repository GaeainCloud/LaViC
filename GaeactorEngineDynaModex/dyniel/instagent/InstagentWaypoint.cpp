#include "InstagentWaypoint.h"
#include "InstagentGlobals.h"

namespace iagnt {

InstagentWaypoint::InstagentWaypoint(QObject *parent)
    : QObject(nullptr)
{

}

void InstagentWaypoint::from_json_array(const QJsonArray &ja)
{

    this->lon_   = ja.at(instwp_key_lon).toDouble();
    this->lat_   = ja.at(instwp_key_lat).toDouble();
    this->hgt_   = ja.at(instwp_key_hgt).toDouble();
    this->ref_   = ja.at(instwp_key_ref).toInt(0);
    this->virt_t_= ja.at(instwp_key_t).toDouble();

}

void InstagentWaypoint::to_json_array(QJsonArray &ja)
{
    ja.append(this->lon_);
    ja.append(this->lat_);
    ja.append(this->hgt_);
    ja.append(this->ref_);
    ja.append(this->virt_t_);
}

void InstagentWaypoint::from_arma(const arma::vec5 &pos)
{
    this->lon_   = pos(instwp_key_lon);
    this->lat_   = pos(instwp_key_lat);
    this->hgt_   = pos(instwp_key_hgt);
    this->ref_   = pos(instwp_key_ref);
    this->virt_t_= pos(instwp_key_t  );
}



}


