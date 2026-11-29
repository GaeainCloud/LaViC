#include "InstagentWaypointEx.h"
#include "InstagentGlobals.h"

#include <spline.hpp>
#include <armadillo>
namespace iagnt {

InstagentWaypointEx::InstagentWaypointEx(QObject *parent)
    : InstagentWaypoint(nullptr)
{

}

//void InstagentWaypointEx::from_json_array(const QJsonArray &ja)
//{
//    iagnt::InstagentWaypoint::from_json_array(ja);
//    this->use_extension_ = 0;
//}

//void InstagentWaypointEx::to_json_array(QJsonArray &ja)
//{
//    iagnt::InstagentWaypoint::to_json_array(ja);
//}

void InstagentWaypointEx::from_json_object(const QJsonObject &jo)
{
    auto wpja = jo["wpsCore"].toArray();
    iagnt::InstagentWaypoint::from_json_array(wpja);
    this->use_extension_    = jo["useExt"].toInt(0);
    switch(this->use_extension_) {
    case 0: {
        this->speed_            = 0.0;
        this->roll_             = 0.0;
        this->pitch_            = 0.0;
        this->yaw_              = 0.0;
        this->yawex_            = 0.0;
        break;
    }
    case 1: {
        this->speed_            = jo["speed"] .toDouble(0.0);
        this->roll_             = jo["roll"]  .toDouble(0.0);
        this->pitch_            = jo["pitch"] .toDouble(0.0);
        this->yaw_              = jo["yaw"]   .toDouble(0.0);
        this->yawex_            = jo["yawEx"] .toDouble(0.0);
        break;
    }
    }

}

void InstagentWaypointEx::to_json_object(QJsonObject &jo)
{
    QJsonArray wpja;
    iagnt::InstagentWaypoint::to_json_array(wpja);
    jo["wpsCore"]= wpja;
    jo["useExt"] = this->use_extension_;
    switch(this->use_extension_) {
    case 0: {
        break;
    }
    case 1: {
        jo["speed"]  = this->speed_;
        jo["roll"]   = this->roll_;
        jo["pitch"]  = this->pitch_;
        jo["yaw"]    = this->yaw_;
        jo["yawEx"]  = this->yawex_;
        break;
    }
    }

}

void InstagentWaypointEx::from_arma(const arma::vec5 &pos)
{
    iagnt::InstagentWaypoint::from_arma(pos);
    this->use_extension_ = 0;
}

}


