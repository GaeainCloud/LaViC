#include "VehicleStanleyPursuitTaskPackage.h"
#include <armadillo>
#include "InstagentGlobals.h"
#include "InstagentUtilities.h"
#include "VehicleModel.h"

namespace iagnt {

VehicleStanleyPursuitTaskPackage::VehicleStanleyPursuitTaskPackage(QObject *parent)
    : LinearTaskPackage{parent}
    , trajectory_(new iagnt::VehicleStanleyPursuitTaskPackage::TargetCourse())
    , vehicle_(new iagnt::VehicleModel(nullptr))
{

}

VehicleStanleyPursuitTaskPackage::~VehicleStanleyPursuitTaskPackage()
{
    if(vehicle_)
    {
        vehicle_->deleteLater();
    }
}

void VehicleStanleyPursuitTaskPackage::prepare(QJsonObject settingsjo)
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
        /**
         def cal_phi(ref_path, i):
            if i == len(ref_path) - 1:
                return math.atan2(ref_path[i, 1] - ref_path[i - 1, 1], ref_path[i, 0] - ref_path[i - 1, 0])
            else:
                return math.atan2(ref_path[i + 1, 1] - ref_path[i, 1], ref_path[i + 1, 0] - ref_path[i, 0])
        */
       auto cal_phi = [](const arma::vec &cx, const arma::vec &cy, const int N, int i) {
           if (i == N - 1) {
               return std::atan2(cy(i) - cy(i - 1), cx(i) - cx(i - 1));
           } else {
               return std::atan2(cy(i + 1) - cy(i), cx(i + 1) - cx(i));
           };
        };
        // initialize target course trajectory
        auto N = this->waypoint_size();
        trajectory_->cx_.set_size(N);
        trajectory_->cy_.set_size(N);
        trajectory_->cyaw_.set_size(N);
        for (auto I = 0; I < N; ++I) {
            const auto& lon = this->auto_wps_lon_[I];
            const auto& lat = this->auto_wps_lat_[I];
            iagnt::InstagentUtilities::lonlat2xy(lon,
                                                 lat,
                                                 lon0_,
                                                 lat0_,
                                                 trajectory_->cx_(I),
                                                 trajectory_->cy_(I));
        }
        // update point yaws
        for (auto J = 0; J < N; ++J) {
            // use cx, cy to calculate cyaw
            trajectory_->cyaw_(J) = cal_phi(trajectory_->cx_, trajectory_->cy_, N, J);
        }
        // initialize target index and Lf
        double error_front_axle = 0.0;
        trajectory_->calc_target_index(this->vehicle_,
                                       0,
                                       this->target_index_,
                                       error_front_axle);

    }


}

void VehicleStanleyPursuitTaskPackage::step(const double &v, const double &dt,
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
    this->azimuth_prev_ = this->vehicle_->get_azimuth_by_yaw();

    double steer = 0.0;
    this->trajectory_->stanley_steer_control(this->vehicle_, this->target_index_, steer, this->target_index_);
    this->vehicle_->update(0.0, steer, arma::datum::pi / 180.0 * 42.0);
    std::cout << "Steer/TargetIndex: " << steer << "/" << this->target_index_ << std::endl;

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

//    azimuth = this->vehicle_->get_azimuth_by_yaw();
//    this->pazimuth_ = this->vehicle_->get_azimuth_by_yaw();
}

void VehicleStanleyPursuitTaskPackage::step_prev(double& lon,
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


void VehicleStanleyPursuitTaskPackage::position(double &lon, double &lat, double &hgt, int &ref)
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

VehicleStanleyPursuitTaskPackage::TargetCourse::TargetCourse(){}

void VehicleStanleyPursuitTaskPackage::TargetCourse::calc_target_index(VehicleModel *vehicle, const int last_index, int &index, double &error_front_axle) {

    /**
        def calc_target_index(vehicle, cx, cy,last_target_idx):

            # 计算前轮位置
            fx = vehicle.x + vehicle.L * np.cos(vehicle.yaw)
            fy = vehicle.y + vehicle.L * np.sin(vehicle.yaw)

            # 寻找距离前轮最近的轨迹点
            dx = [fx - icx for icx in cx]
            dy = [fy - icy for icy in cy]
            d = np.hypot(dx, dy)
            dd = d[last_target_idx:]

            target_idx = np.argmin(dd)+last_target_idx

            front_axle_vec_rot_90 = np.array([math.cos(vehicle.yaw - math.pi / 2.0),
                                              math.sin(vehicle.yaw - math.pi / 2.0)])
            error_front_axle = np.dot([dx[target_idx], dy[target_idx]], front_axle_vec_rot_90)

            return target_idx, error_front_axle
     */
    auto fx = vehicle->x + vehicle->L * cos(vehicle->yaw());
    auto fy = vehicle->y + vehicle->L * sin(vehicle->yaw());

    arma::vec dx = fx - this->cx_;
    arma::vec dy = fy - this->cy_;
    arma::vec d = arma::sqrt(arma::pow(dx, 2) + arma::pow(dy, 2));

    // 不能搜索全部，仅搜索路线向前拓展5个以内的索引
    const auto overhead = 5;
    if (last_index + overhead >= dx.n_elem) {
        index = dx.n_elem - 1;
    } else {
        arma::vec dd = d.subvec(last_index, last_index + overhead); //d.n_elem - 1);
        index = arma::index_min(dd) + last_index;
    }

    arma::vec front_axle_vec_rot_90 = {cos(vehicle->yaw() - arma::datum::pi / 2.0),
                                       sin(vehicle->yaw() - arma::datum::pi / 2.0)};
    arma::vec vdxy = {dx(index), dy(index)};
    error_front_axle = arma::dot(vdxy, front_axle_vec_rot_90);

}

void VehicleStanleyPursuitTaskPackage::TargetCourse::stanley_steer_control(VehicleModel *vehicle,
                                                                           int last_target_idx,
                                                                           double &delta,
                                                                           int &current_target_idx) {
    /**
        def stanley_control(vehicle, cx, cy, cyaw, last_target_idx):

            current_target_idx, error_front_axle = calc_target_index(vehicle, cx, cy,last_target_idx)

            if last_target_idx >= current_target_idx:
                current_target_idx = last_target_idx

            # 车辆航向与参考航向之间得角度差
            theta_f = normalize_angle(cyaw[current_target_idx] - vehicle.yaw)

            # 横向距离误差
            theta_e = np.arctan2(k * error_front_axle, vehicle.v)
            delta = normalize_angle(theta_e + theta_f)

            return delta, current_target_idx
     */

    const double k = 0.5; //# 比例系数;
    
    double error_front_axle = 0.0;
    calc_target_index(vehicle, last_target_idx, current_target_idx, error_front_axle);

    if (last_target_idx >= current_target_idx) {
        current_target_idx = last_target_idx;
    }

    /**
     *
        def normalize_angle(angle):
            a = math.fmod(angle + np.pi, 2 * np.pi)
            if a < 0.0:
                a += (2.0 * np.pi)
            return a - np.pi
     *
     */
    auto normalize_angle = [](double angle) {
        auto a = std::fmod(angle + arma::datum::pi, 2.0 * arma::datum::pi);
        if (a < 0.0) {
            a += (2.0 * arma::datum::pi);
        }
        return a - arma::datum::pi;
    };

    auto cyaw = this->cyaw_(current_target_idx);
    auto theta_f = normalize_angle(cyaw - vehicle->yaw());
    auto theta_e = std::atan2(k * error_front_axle, vehicle->v);
    delta = normalize_angle(theta_e + theta_f);
}



}

