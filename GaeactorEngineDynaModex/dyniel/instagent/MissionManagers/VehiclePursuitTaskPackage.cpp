#include "VehiclePursuitTaskPackage.h"
#include <armadillo>
#include "InstagentGlobals.h"
#include "InstagentUtilities.h"
#include "VehicleModel.h"

namespace iagnt {

VehiclePursuitTaskPackage::VehiclePursuitTaskPackage(QObject *parent)
    : LinearTaskPackage{parent}
    , trajectory_(new iagnt::VehiclePursuitTaskPackage::TargetCourse())
    , vehicle_(new iagnt::VehicleModel(nullptr))
{

}

VehiclePursuitTaskPackage::~VehiclePursuitTaskPackage()
{
    if(vehicle_)
    {
        vehicle_->deleteLater();
    }
}

void VehiclePursuitTaskPackage::prepare(QJsonObject settingsjo)
{
    LinearTaskPackage::prepare(settingsjo);

    // initial position
    plon_ = this->auto_wps_lon_[0];
    plat_ = this->auto_wps_lat_[0];
    phgt_ = this->auto_wps_hgt_[0];
    pref_ = this->auto_wps_ref_[0];

    lon0_ = plon_;
    lat0_ = plat_;
    this->vehicle_->steer = 0.0;
    this->vehicle_->x = 0.0;
    this->vehicle_->y = 0.0;
    this->vehicle_->set_yaw(0.0);

    // extract bicycle vehicle model
    if (this->auto_wps_hgt_.size() > 1) {
        auto plonnxt = this->auto_wps_lon_[1];
        auto platnxt = this->auto_wps_lat_[1];

        this->pazimuth_ = iagnt::InstagentUtilities::lonlat_azimuth(this->plon_,
                                                                    this->plat_,
                                                                    plonnxt,
                                                                    platnxt);

        this->vehicle_->set_yaw_by_azimuth(this->pazimuth_ / 180.0 * arma::datum::pi);
    }

    {
        // initialize target course trajectory
        trajectory_->cx_.set_size(this->waypoint_size());
        trajectory_->cy_.set_size(this->waypoint_size());
        auto N = this->waypoint_size();
        for (auto I = 0; I < N; ++I) {
            const auto& lon = this->lnr_lon_(I);
            const auto& lat = this->lnr_lat_(I);
            iagnt::InstagentUtilities::lonlat2xy(lon,
                                                 lat,
                                                 lon0_,
                                                 lat0_,
                                                 trajectory_->cx_(I),
                                                 trajectory_->cy_(I));
        }
        // initialize target index and Lf
        trajectory_->search_target_index(this->vehicle_,
                                         this->target_index_,
                                         this->Lf_);

    }


}

void VehiclePursuitTaskPackage::step(const double &v, const double &dt,
                                     double &lon, double &lat, double &hgt, int &ref,
                                     double &roll, double &pitch, double &azimuth)
{
    if (is_single_waypoint()) {
        position(lon, lat, hgt, ref);
        return;
    }

    {
        this->vehicle_->v = v;
        this->vehicle_->dt = dt;
    }
//    //    this->current_totals_ += dt * v;
//    this->increment_current_totals(dt * v);

    this->lon_prev_ = this->plon_;
    this->lat_prev_ = this->plat_;
    this->hgt_prev_ = this->phgt_;
    this->azimuth_prev_ = this->vehicle_->get_azimuth_by_yaw() / arma::datum::pi * 180.0;

    double steer = 0.0;
    this->trajectory_->pure_pursuit_steer_control(this->vehicle_, this->target_index_, steer, this->target_index_);
    this->vehicle_->update(0.0, steer, arma::datum::pi / 180.0 * 42.0);

    // convert the location back to lon/lat
    iagnt::InstagentUtilities::xy2lonlat(this->vehicle_->x,
                                         this->vehicle_->y,
                                         this->lon0_,
                                         this->lat0_,
                                         this->plon_,
                                         this->plat_);

    double dummy_leading_lon = 0.0;
    double dummy_leading_lat = 0.0;

    auto isgs = this->target_index_ >= this->waypoint_size() ? this->waypoint_size() - 1 : this->target_index_;
    auto totalsg = this->lnr_sgs_(isgs);

    barycentric_interpolate_(totalsg,
                             dummy_leading_lon,
                             dummy_leading_lat,
                             this->phgt_,
                             this->pref_);

    // position updated
    lon = this->plon_;
    lat = this->plat_;
    hgt = this->phgt_;
    ref = this->pref_;

    this->roll_prev_ = this->roll_;
    this->pitch_prev_ = this->pitch_;
    this->azimuth_prev_ = this->azimuth_;

    this->roll_ = 0.0;

    // compute pitch
    this->pitch_ = iagnt::InstagentUtilities::lonlat_pitch(this->lon_prev_,
                                                    this->lat_prev_,
                                                    this->hgt_prev_,
                                                    lon,
                                                    lat,
                                                    hgt);

    this->azimuth_ = iagnt::InstagentUtilities::lonlat_azimuth(this->lon_prev_,
                                                        this->lat_prev_,
                                                        lon,
                                                        lat);

    roll = this->roll_;
    pitch = this->pitch_;
    azimuth = this->azimuth_;
//    azimuth = this->vehicle_->get_azimuth_by_yaw() / arma::datum::pi * 180.0;
    this->pazimuth_ = azimuth;
}

void VehiclePursuitTaskPackage::step_prev(double& lon,
                       double& lat,
                       double&hgt,
                       int& ref,
                       double& roll,
                       double& pitch,
                       double& azimuth)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = this->ref_prev_;

    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}

void VehiclePursuitTaskPackage::position(double &lon, double &lat, double &hgt, int &ref)
{
    if (is_single_waypoint()) {
        lon = this->auto_wps_lon_[0];
        lat = this->auto_wps_lat_[0];
        hgt = this->auto_wps_hgt_[0];
        ref = this->auto_wps_ref_[0];
        return;
    }

    lon = this->plon_;
    lat = this->plat_;
    hgt = this->phgt_;
    ref = this->pref_;


}

VehiclePursuitTaskPackage::TargetCourse::TargetCourse(){}

void VehiclePursuitTaskPackage::TargetCourse::search_target_index(VehicleModel *vehicle, int &index, double &Lf) {
    if (old_nearest_point_index_ == -1) {
        arma::vec dx = vehicle->x - cx_;
        arma::vec dy = vehicle->y - cy_;
        arma::vec d = arma::sqrt(arma::pow(dx, 2) + arma::pow(dy, 2));
        index = arma::index_min(d);
        old_nearest_point_index_ = index;
    }
    else {
        index = old_nearest_point_index_;
        if (index + 1 >= cx_.n_elem) {
            old_nearest_point_index_ = index;
        } else {
            double distance_this_index = arma::norm(arma::vec({cx_(index) - vehicle->x, cy_(index) - vehicle->y}));

            while (true) {
                double distance_next_index = arma::norm(arma::vec({cx_(index+1) - vehicle->x, cy_(index+1) - vehicle->y}));
                if (distance_this_index < distance_next_index) {
                    break;
                }
                index = (index + 1) < cx_.n_elem ? index + 1 : index;
                distance_this_index = distance_next_index;
                if (index + 1 >= cx_.n_elem) {
                    old_nearest_point_index_ = index;
                    break;
                }
            }
            old_nearest_point_index_ = index;
        }
    }

    // Lf = k * vehicle.v + Lfc  # 根据速度更新预瞄距离
    Lf = vehicle->v * 0.1 + 1.0;  // 根据速度更新预瞄距离

    // 搜索预瞄点索引
    while (Lf > arma::norm(arma::vec({cx_(index) - vehicle->x, cy_(index) - vehicle->y}))) {
        if ((index + 1) >= cx_.n_elem) {
            break;
        }
        index += 1;
    }

}

void VehiclePursuitTaskPackage::TargetCourse::pure_pursuit_steer_control(VehicleModel *vehicle, int pind, double &delta, int &ind) {
    /**
        def pure_pursuit_steer_control(vehicle, trajectory, pind):
            ind, Lf = trajectory.search_target_index(vehicle)

            if pind >= ind:
                ind = pind

            if ind < len(trajectory.cx):
                tx = trajectory.cx[ind]
                ty = trajectory.cy[ind]
            else:  # toward goal
                tx = trajectory.cx[-1]
                ty = trajectory.cy[-1]
                ind = len(trajectory.cx) - 1

            alpha = math.atan2(ty - vehicle.y, tx - vehicle.x) - vehicle.yaw
            delta = math.atan2(2.0 * vehicle.L * math.sin(alpha) , Lf)

            return delta, ind
     */
    double Lf = 0.0;
    this->search_target_index(vehicle, ind, Lf);

    if (pind >= ind) {
        ind = pind;
    }

    double tx = 0.0;
    double ty = 0.0;
    if (ind < this->cx_.n_elem) {
        tx = this->cx_(ind);
        ty = this->cy_(ind);
    } else {
        tx = this->cx_(this->cx_.n_elem - 1);
        ty = this->cy_(this->cy_.n_elem - 1);
        ind = this->cx_.n_elem - 1;
    }

    double alpha = atan2(ty - vehicle->y, tx - vehicle->x) - vehicle->yaw();
    delta = atan2(2.0 * vehicle->L * sin(alpha), Lf);

}



}

