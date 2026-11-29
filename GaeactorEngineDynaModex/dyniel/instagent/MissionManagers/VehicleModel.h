#ifndef VEHICLEMODEL_H
#define VEHICLEMODEL_H

#include <QObject>
#include <armadillo>
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT VehicleModel : public QObject
{
    Q_OBJECT
public:

    explicit VehicleModel(QObject *parent);



public:

    double steer = 0.0;
    double x = 0.0;
    double y = 0.0;
    double v = 2.0;
    double dt = 0.1;
    double L = 3.0;
    double x_front = 0.0;
    double y_front = 0.0;

private:

    double yaw_ = 0.0;

public:

    VehicleModel(double x = 0.0,
                 double y = 0.0,
                 double yaw = 0.0,
                 double v = 0.0,
                 double dt = 0.1,
                 double L = 3.0);

    void update(double a,
                double delta,
                double max_steer = arma::datum::pi);

    double yaw() const;
    void set_yaw(double newYaw);

    double get_azimuth_by_yaw() const;
    void set_yaw_by_azimuth(double newAzimuth);
};

class INSTAGENT_EXPORT VehicleInfo {
public:
    double L = 5.0;
    double W = 3.0;
    double LF = 5.8;
    double LB = 0.8;
    double MAX_STEER = 0.6;
    double TR = 0.5;
    double TW = 0.5;
    double WD = 3.0;
    double LENGTH = 6.6;

    VehicleInfo(double L = 5.0,
                double W = 3.0,
                double LF = 5.8,
                double LB = 0.8,
                double MAX_STEER = 0.6,
                double TR = 0.5,
                double TW = 0.5,
                double WD = 3.0,
                double LENGTH = 6.6);
};

class INSTAGENT_EXPORT VehicleSteeringPurePursuitCtrl {

public:

    static double compute_steering_angle(const VehicleModel& vehicle,
                                         double tx,
                                         double ty);




};

}



#endif // VEHICLEMODEL_H
