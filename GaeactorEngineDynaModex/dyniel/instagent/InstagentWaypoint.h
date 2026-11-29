#ifndef INSTAGENTWAYPOINT_H
#define INSTAGENTWAYPOINT_H

#include "instagent_export_globals.h"
#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <armadillo>

namespace iagnt {

class INSTAGENT_EXPORT InstagentWaypoint : public QObject
{
    Q_OBJECT
public:
    explicit InstagentWaypoint(QObject *parent = nullptr);

protected:

    void from_json_array(const QJsonArray& ja);
    void to_json_array(QJsonArray& ja);

    /**
     * @brief from_arma
     * @param pos [lon, lat, hgt, ref, virtt]
     */
    void from_arma(const arma::vec5& pos);

public:

    double lon_;    // deg
    double lat_;    // deg
    double hgt_;    // m
    int    ref_;    // 0-relative, 1-absolute, ref=0, hgt = 0, means on ground
    double virt_t_ = 0;  // s




};





}



#endif // INSTAGENTWAYPOINT_H
