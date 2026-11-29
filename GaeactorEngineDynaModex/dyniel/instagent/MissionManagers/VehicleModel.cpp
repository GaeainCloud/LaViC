#include "VehicleModel.h"

iagnt::VehicleModel::VehicleModel(QObject *parent)
    : QObject(nullptr)
{

}

iagnt::VehicleModel::VehicleModel(double x, double y, double yaw, double v, double dt, double L) {
    this->steer = 0;
    this->x = x;
    this->y = y;
    this->yaw_ = yaw;
    this->v = v;
    this->dt = dt;
    this->L = L;
    this->x_front = x + L * cos(yaw);
    this->y_front = y + L * sin(yaw);
}

void iagnt::VehicleModel::update(double a, double delta, double max_steer) {
    delta = std::max(-max_steer, std::min(delta, max_steer));
    this->steer = delta;

    this->x = this->x + this->v * cos(this->yaw_) * this->dt;
    this->y = this->y + this->v * sin(this->yaw_) * this->dt;
    this->yaw_ = this->yaw_ + this->v / this->L * tan(delta) * this->dt;

    this->v = this->v + a * this->dt;
    this->x_front = this->x + this->L * cos(this->yaw_);
    this->y_front = this->y + this->L * sin(this->yaw_);
}

iagnt::VehicleInfo::VehicleInfo(double L,
                                double W,
                                double LF,
                                double LB,
                                double MAX_STEER,
                                double TR,
                                double TW,
                                double WD,
                                double LENGTH) {
    this->L = L;
    this->W = W;
    this->LF = LF;
    this->LB = LB;
    this->MAX_STEER = MAX_STEER;
    this->TR = TR;
    this->TW = TW;
    this->WD = WD;
    this->LENGTH = LENGTH;
}

double iagnt::VehicleSteeringPurePursuitCtrl::compute_steering_angle(const VehicleModel &vehicle, double tx, double ty) {

    const double k = 0.1;        // 预瞄距离系数
    const double Lfc = 3.0;      //初始预瞄距离
    double Lf = k * vehicle.v + Lfc;  // 根据速度更新预瞄距离
    double alpha = std::atan2(ty - vehicle.y, tx - vehicle.x) - vehicle.yaw();
    double delta = std::atan2(2.0 * vehicle.L * std::sin(alpha) , Lf);

    return delta;
}


namespace iagnt {
double VehicleModel::yaw() const
{
    return yaw_;
}

void VehicleModel::set_yaw(double newYaw)
{
    yaw_ = newYaw;
}

double VehicleModel::get_azimuth_by_yaw() const
{
    /**
     * atan2 means yaw
     *      atan2: -180    -90     0  90   180
     * atan2 - 90: -270   -180   -90   0   90
     *    azimuth:  270    180    90   0   270+
     *
     */
    auto a = this->yaw_ - arma::datum::pi / 2.0;
    if (a < 0.0) {
        return -a;
    } else {
        return 2.0 * arma::datum::pi - a;
    }
}

void VehicleModel::set_yaw_by_azimuth(double newAzimuth)
{
    /**
     * atan2 means yaw
     *
     *      atan2: -180    -90     0  90   180
     * atan2 - 90: -270   -180   -90   0   90
     *    azimuth:  270    180    90   0   270+
     *
     */
    // use azimuth to set yaw
    auto a = newAzimuth;
    if (a <= arma::datum::pi * 3.0 / 2.0) {
        this->yaw_ = -a + arma::datum::pi / 2.0;
    } else {
        this->yaw_ = 2.0 * arma::datum::pi - a + arma::datum::pi / 2.0;
    }
}

}
