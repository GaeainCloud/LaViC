#include "GeneralMainPathFollower.h"

GeneralMainPathFollower::GeneralMainPathFollower()
{
}

void GeneralMainPathFollower::init(double lon,
                                   double lat,
                                   double hgt,
                                   int ref,
                                   double roll,
                                   double pitch,
                                   double azimuth,
                                   double speed,
                                   double acceleration,
                                   double azimuth_speed)
{
    this->dx_ = 100.0;
    this->dy_ = 100.0;

    this->lon_ = lon;
    this->lat_ = lat;
    this->hgt_ = hgt;
    this->ref_ = ref;

    this->roll_ = roll;
    this->pitch_ = pitch;
    this->azimuth_ = azimuth;

    this->current_location_ = {this->lon_, this->lat_, this->hgt_};
    this->current_attitude_ = {this->roll_, this->pitch_, this->azimuth_};

    this->speed_ = speed;
    this->acceleration_ = acceleration;
    this->azimuth_speed_ = azimuth_speed;

}

void GeneralMainPathFollower::config(double V_max,
                                     double V_min,
                                     double a_max,
                                     double omega_max,
                                     double d_slow)
{
    this->V_max_ = V_max;
    this->V_min_ = V_min;
    this->a_max_ = a_max;
    this->omega_max_ = omega_max;
    this->d_slow_ = d_slow;
}

void GeneralMainPathFollower::update_leader(double dt,
                                            double ldr_lon,
                                            double ldr_lat,
                                            double ldr_hgt,
                                            int ldr_ref,
                                            double ldr_roll,
                                            double ldr_pitch,
                                            double ldr_azimuth,
                                            double ldr_speed,
                                            double ldr_acceleration,
                                            double ldr_azimuth_speed,
                                            double formOffsetX,
                                            double formOffsetY,
                                            double formOffsetZ)
{
    if (fabs(ldr_lon) < 1E-12 || fabs(ldr_lat) < 1E-12) {
        return;
    }

//    [lontrans, lattrans] = xy2lonlat(offsetX, offsetY, ldrlon, ldrlat, R);
//    [lontrans, lattrans] = lonlat_rotate(lontrans, lattrans, ldrlon, ldrlat, -az, R);

    auto lonref = this->current_location_.lon_;
    auto latref = this->current_location_.lat_;
    auto lontrans = 0.0;
    auto lattrans = 0.0;
    Tools::xy2lonlat(formOffsetX, formOffsetY, ldr_lon, ldr_lat, lontrans, lattrans);
    Tools::lonlat_rotate(ldr_lon, ldr_lat, lontrans, lattrans, -ldr_azimuth, lontrans, lattrans);

    Location target_location = {lontrans, lattrans, ldr_hgt};

    Attitude att = {0.0,0.0,ldr_azimuth};
    this->losHeading1stTargetLocation(dt, target_location, att);

    this->update_current_location_attitude();
}

void GeneralMainPathFollower::step(double dt,
                                   double &lon,
                                   double &lat,
                                   double &hgt,
                                   int &ref,
                                   double &roll,
                                   double &pitch,
                                   double &azimuth)
{
    lon = this->lon();
    lat = this->lat();
    hgt = this->hgt();
    ref = this->ref();

    roll = this->roll();
    pitch = this->pitch();
    azimuth = this->azimuth();
}

double GeneralMainPathFollower::lon() const { return lon_; }

double GeneralMainPathFollower::lat() const { return lat_; }

double GeneralMainPathFollower::hgt() const { return hgt_; }

int GeneralMainPathFollower::ref() const { return ref_; }

double GeneralMainPathFollower::roll() const { return roll_; }

double GeneralMainPathFollower::pitch() const { return pitch_; }

double GeneralMainPathFollower::azimuth() const { return azimuth_; }

double GeneralMainPathFollower::speed() const { return speed_; }

double GeneralMainPathFollower::acceleration() const { return acceleration_; }

double GeneralMainPathFollower::azimuth_speed() const { return azimuth_speed_; }

void GeneralMainPathFollower::losHeading1stTargetLocation(double time_step,
                                                          Location target_location,
                                                          Attitude target_attitude)
{
    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;

    };

//    auto debug_vector = [](arma::vec3 v){

//        DebugVector dbgv;
//        dbgv.load(v);
//        std::cout << "";
//    };

//    auto debug_vector2 = [](arma::vec3 v){

//        DebugVector dbgv;
//        dbgv.load(v);
//        std::cout << "";
//    };

    auto target_yaw_correct = [](double tgt_azimuth){
        if (fabs(tgt_azimuth) > 360.0) {
            return 0.0;
        }
        return tgt_azimuth;
    };

    target_attitude.yaw_ = target_yaw_correct(target_attitude.yaw_);

    // 距离目标点还远，还是要继续飞向目标点
    //    Location target_location = target_location_list_[0];
    arma::vec3 target_position;
    target_location.toPosition(current_location_, target_position);
    arma::vec3 current_position;
    current_location_.toPosition(current_location_, current_position);

    // 计算LOS向量
    arma::vec3 los_vector = target_position - current_position;
    arma::vec3 los_direction = los_vector / arma::norm(los_vector);

    //    auto target_attitude = target_attitude_list_[0];
//    debug_vector(los_direction);

    // 计算与目标点距离
    auto d2tgt = arma::norm(los_vector);
    // 计算理想的转弯半径
    auto target_yaw_dgr = target_attitude.yaw_;
    auto target_yaw_rad = d2r(target_yaw_dgr);

    auto current_yaw_dgr = current_attitude_.yaw_;
    auto current_yaw_rad = d2r(current_attitude_.yaw_);

    //    ideal_turn_radius_ =
    //        d2tgt * d2tgt / (2 * d2tgt * std::cos(target_yaw_rad - current_yaw_rad));
    //    if (ideal_turn_radius_ < approaching_radius_)
    //    {
    //        ideal_turn_radius_ = approaching_radius_;
    //    }

    ideal_turn_radius_ = approaching_radius_;

    // 更新姿态（俯仰角和偏航角）
    auto target_pitch_rad = std::atan2(los_direction(2),
                                       std::sqrt(los_direction(0) * los_direction(0) +
                                                 los_direction(1) * los_direction(1)));
    auto target_pitch_dgr = r2d(target_pitch_rad);

    target_yaw_rad = std::atan2(los_direction(1), los_direction(0));
    target_yaw_dgr = r2d(target_yaw_rad);

    {
        if(fabs(target_yaw_dgr - pre_target_yaw_dgr_) > 270){
            if(target_yaw_dgr < 0){
                target_yaw_dgr += 360;
            } else {
                target_yaw_dgr -= 360;
            }
        }
    }
    pre_target_yaw_dgr_ = target_yaw_dgr;

    // 更新姿态
    target_attitude.set(0.0, r2d(target_pitch_rad), target_yaw_dgr);

    // 限制转动速度
    auto delta_pitch_dgr = target_pitch_dgr - current_attitude_.pitch_;
    auto delta_azimuth_dgr = target_yaw_dgr - current_yaw_dgr;

    auto delta_pitch_rad = d2r(delta_pitch_dgr);
    auto delta_azimuth_rad = d2r(delta_azimuth_dgr);

    if (std::abs(delta_pitch_rad) > omega_max_ * time_step)
    {
        delta_pitch_rad = omega_max_ * time_step * delta_pitch_rad / std::abs(delta_pitch_rad);
    }
    if (std::abs(delta_azimuth_rad) > omega_max_ * time_step)
    {
        delta_azimuth_rad = omega_max_ * time_step * delta_azimuth_rad / std::abs(delta_azimuth_rad);
    }

    delta_pitch_dgr = r2d(delta_pitch_rad);
    delta_azimuth_dgr = r2d(delta_azimuth_rad);

    current_attitude_.pitch_ += delta_pitch_dgr;
    current_attitude_.yaw_   += delta_azimuth_dgr;

    // 减速逻辑：根据与目标距离调整速度
    auto desired_speed = 0.0;
    if (d2tgt < d_slow_)
    {
        // 线性减速，最低速度为V_min
        desired_speed = V_min_ + (V_max_ - V_min_) * d2tgt / d_slow_;
    }
    else
    {
        // 保持最大速度
        desired_speed = V_max_;
    }
    // 计算新的速度向量

    current_yaw_rad = d2r(current_attitude_.yaw_);
    auto current_pitch_rad = d2r(current_attitude_.pitch_);
    arma::vec3 desired_velocity = desired_speed * arma::vec3{std::cos(current_pitch_rad) * std::cos(current_yaw_rad),
                                                             std::cos(current_pitch_rad) * std::sin(current_yaw_rad),
                                                             std::sin(current_pitch_rad)};

//    debug_vector2(desired_velocity);

    // 限制加速度
    arma::vec3 velocity_change = desired_velocity - current_velocity_;
    //    if (arma::norm(velocity_change) > a_max_ * time_step)
    //    {
    //        velocity_change = a_max_ * time_step * velocity_change / arma::norm(velocity_change);
    //    }
    // 更新速度
    //    debug_vector(current_velocity_);
    current_velocity_ += velocity_change;
    //    debug_vector(current_velocity_);

    // 更新位置
    current_position += current_velocity_ * time_step;
    // 更新位置到经纬度
    current_location_.fromPosition(current_location_, current_position);
}

void GeneralMainPathFollower::update_current_location_attitude()
{
    this->lon_ = this->current_location_.lon_;
    this->lat_ = this->current_location_.lat_;
    this->hgt_ = this->current_location_.alt_;

    this->roll_ = this->current_attitude_.roll_;
    this->pitch_ = this->current_attitude_.pitch_;
    this->azimuth_ = Tools::angle2azimuth(this->current_attitude_.yaw_);
}

double GeneralMainPathFollower::Tools::lonlat_distance(double lon1, double lat1, double lon2, double lat2)
{
    if (fabs(lon1 - lon2) < 1E-8 && fabs(lat1 - lat2) < 1E-8)
    {
        return 0.0; // locations are too close to each other
    }

    double x2 = 0.0;
    double y2 = 0.0;

    // compute the (lon2, lat2) coordinate w.r.t. (lon1, lat1)
    lonlat2xy(lon2, lat2, lon1, lat1, x2, y2);

    auto length = sqrt(x2 * x2 + y2 * y2);

    return length;
}

double GeneralMainPathFollower::Tools::lonlatalt_distance(double lon1, double lat1, double alt1, double lon2, double lat2, double alt2)
{
    auto distance = lonlat_distance(lon1, lat1, lon2, lat2);
    auto delta_alt = alt2 - alt1;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

double GeneralMainPathFollower::Tools::lonlatalt_distance(Location loc1, Location loc2)
{
    auto distance = lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto delta_alt = loc2.alt_ - loc1.alt_;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

void GeneralMainPathFollower::Tools::lonlat2xy(double loni, double lati,
                                               double origin_loni, double origin_lati,
                                               double &x, double &y)
{
    //    const double LATLON_TO_CM = 1.113195f;
    //    double lati_int = lati * 1e7;
    //    double loni_int = loni * 1e7;
    //    double origin_loni_int = origin_loni * 1e7;
    //    double origin_lati_int = origin_lati * 1e7;
    //    x = (lati_int - origin_lati_int) * LATLON_TO_CM / 100.0;
    //    y = (loni_int - origin_loni_int) * LATLON_TO_CM * longitude_scale(origin_lati) / 100.0;

    auto r2d = [](double rad)
    {
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr)
    {
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;
    };

    /**
        function [x, y] = latlon_to_xy(delta_lat, delta_lon, R)
            x = deg2rad(delta_lon) * R * cos(deg2rad(delta_lat));
            y = deg2rad(delta_lat) * R;
        end
     */
    auto R = 6371000.0;
    auto delta_lat = lati - origin_lati;
    auto delta_lon = loni - origin_loni;
    x = d2r(delta_lon) * R * cos(d2r(delta_lat));
    y = d2r(delta_lat) * R;
}

void GeneralMainPathFollower::Tools::xy2lonlat(double x, double y,
                                               double origin_loni, double origin_lati,
                                               double &loni, double &lati)
{
    //    const double LATLON_TO_CM = 1.113195f;

    //    // dx dy 单位为米 origin_lati、origin_lonti、lati、lonti单位为度
    //    double dlati = 0.0;
    //    double dloni = 0.0;

    //    dlati = x * 100 / LATLON_TO_CM;
    //    dloni = y * 100 / LATLON_TO_CM / longitude_scale(origin_lati);
    //    lati = (origin_lati * 1.0e7 + dlati) / 1.0e7;
    //    loni = (origin_loni * 1.0e7 + dloni) / 1.0e7;

    auto r2d = [](double rad)
    {
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr)
    {
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;
    };

    /**
        function [lat, lon] = xy_to_latlon(x, y, initial_lat, initial_lon, R)
            lat = initial_lat + rad2deg(y / R);
            lon = initial_lon + rad2deg(x / (R * cos(deg2rad(initial_lat))));
        end
     */
    auto R = 6371000.0;
    lati = origin_lati + r2d(y / R);
    loni = origin_loni + r2d(x / (R * cos(d2r(origin_lati))));
}

void GeneralMainPathFollower::Tools::lonlat_translate(const double lonref,
                                                      const double latref,
                                                      const double transdist,
                                                      const double direction,
                                                      double &lon,
                                                      double &lat)
{

    auto angle = azimuth2angle(direction);
    auto angle_rad = angle / 180.0 * arma::datum::pi;

    // unit directional complex
    double ux = transdist * std::cos(angle_rad);
    double uy = transdist * std::sin(angle_rad);

    xy2lonlat(ux, uy, lonref, latref, lon, lat);

    return;
}

void GeneralMainPathFollower::Tools::lonlat_rotate(const double lonref,
                                                   const double latref,
                                                   const double lon,
                                                   const double lat,
                                                   const double theta,
                                                   double &lonr,
                                                   double &latr)
{
    auto rotate_theta_3d = [](arma::vec3 n, double theta) -> arma::mat33
    {
        // references: google report with ID: ADA484864
        const double &n1 = n(0);
        const double &n2 = n(1);
        const double &n3 = n(2);
        arma::mat33 ncross;
        ncross << 0.0 << -n3 << n2 << arma::endr
               << n3 << 0.0 << -n1 << arma::endr
               << -n2 << n1 << 0.0 << arma::endr;
        const arma::mat33 part1 = (1 - cos(theta)) * n * n.t();
        const arma::mat33 part2 = cos(theta) * arma::eye(3, 3);
        const arma::mat33 part3 = sin(theta) * ncross;
        return part1 + part2 + part3;
    };

    auto rotate_theta_2d = [&rotate_theta_3d](arma::vec2 v0, double theta) -> arma::vec2
    {
        arma::vec3 n = {0, 0, 1};
        arma::mat33 rot = rotate_theta_3d(n, theta);
        arma::vec3 vorig = {v0(0), v0(1), 0};
        arma::vec3 vrot = rot * vorig;
        arma::vec2 vres = {vrot(0), vrot(1)};
        return vres;
    };

    if (fabs(lonref - lon) < 1E-12 && fabs(latref - lat) < 1E-12)
    {
        return;
    }

    double x = 0.0;
    double y = 0.0;
    lonlat2xy(lon, lat, lonref, latref, x, y);

    arma::vec2 xy = rotate_theta_2d(arma::vec2({x, y}), theta / 180.0 * arma::datum::pi);

    // xy to lonlat
    xy2lonlat(xy(0), xy(1), lonref, latref, lonr, latr);
}

double GeneralMainPathFollower::Tools::azimuth2angle(double azimuth_dgr)
{
    const auto cnstpi = arma::datum::pi;

    // 确保方位角在0~360范围内
    if (azimuth_dgr < 0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
        azimuth_dgr += 360.0;
    }
    if (azimuth_dgr > 360.0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
    }

    // 将方位角从度转换为弧度
    double radians = azimuth_dgr * cnstpi / 180.0;
    // 计算从x轴正方向到点的连线的角度
    double angle = cnstpi / 2.0 - radians; // 从正北到正东的角度
    // 确保角度在-π到π之间
    if (angle < -cnstpi)
    {
        angle += 2 * cnstpi;
    }
    if (angle > cnstpi)
    {
        angle -= 2 * cnstpi;
    }
    return angle * (180.0 / cnstpi); // 转换为度
}

double GeneralMainPathFollower::Tools::angle2azimuth(double angle_dgr)
{
    const auto cnstpi = arma::datum::pi;
    // 将坐标角从度转换为弧度
    double radians = angle_dgr * cnstpi / 180.0;
    if (radians < -cnstpi)
    {
        radians += 2 * cnstpi;
    }
    if (radians > cnstpi)
    {
        radians -= 2 * cnstpi;
    }
    auto azimuth = cnstpi / 2.0 - radians;

    auto azimuth_dgr = azimuth * (180.0 / cnstpi); // 转换为度

    if (azimuth_dgr < 0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
        azimuth_dgr += 360.0;
    }
    if (azimuth_dgr > 360.0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
    }

    return azimuth_dgr;
}

arma::vec2 GeneralMainPathFollower::Tools::speed2velocity(double speed, double azimuth)
{
    auto angle_dgr = Tools::azimuth2angle(azimuth);
    auto angle_rad = angle_dgr / 180.0 * arma::datum::pi;
    arma::vec2 unit_vector = {std::cos(angle_rad), std::sin(angle_rad)};
    return unit_vector * speed;
}

double GeneralMainPathFollower::Tools::longitude_scale(double lat)
{
    auto data_limit = [](double d, double v1, double v2)
    {
        if (d < v1)
        {
            return v1;
        }
        else if (d > v2)
        {
            return v2;
        }
        else
        {
            return d;
        }
    };
    //    double y;
    //    y=cos(lat/57.3);
    //    if(y<0.01) y=0.01;
    //    return y;

    static const double DEG2RAD = 0.01745329251994329576923690768489;
    auto scale = cos(lat * DEG2RAD);
    const double llimit = 0.01000000000;
    const double ulimit = 1.00000000000;
    return data_limit(scale, llimit, ulimit);
}
