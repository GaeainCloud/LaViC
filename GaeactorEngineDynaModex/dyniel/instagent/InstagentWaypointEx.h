#ifndef INSTAGENTWAYPOINTEX_H
#define INSTAGENTWAYPOINTEX_H

#include "instagent_export_globals.h"
#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <armadillo>
#include "InstagentWaypoint.h"

namespace iagnt {

class INSTAGENT_EXPORT InstagentWaypointEx : public InstagentWaypoint
{
    Q_OBJECT
public:
    explicit InstagentWaypointEx(QObject *parent = nullptr);

//    void from_json_array(const QJsonArray& ja);
//    void to_json_array(QJsonArray& ja);

    void from_json_object(const QJsonObject& jo);
    void to_json_object(QJsonObject& jo);
    void from_arma(const arma::vec5& pos);

    // 0 - DON'T USE EXTENSION, 1 - USE EXTENSION
    int use_extension_ = 0;
    double speed_;
    double roll_;
    double pitch_;
    double yaw_;
    double yawex_;


};





}



#endif // INSTAGENTWAYPOINTEX_H
