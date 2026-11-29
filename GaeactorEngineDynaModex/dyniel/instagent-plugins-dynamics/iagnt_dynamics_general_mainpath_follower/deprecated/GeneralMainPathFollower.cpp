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

    this->speed_ = speed;
    this->acceleration_ = acceleration;
    this->azimuth_speed_ = azimuth_speed;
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
    /**
     %% 对于领航者
     % v0 ldr_speed
        % v00 领航者的速度向量，是二维向量，对应于映射与xy平面的经纬度坐标系下的速度
        % r0 ldr_acceleration
        % w0 领航者的角速度 ldr_azimuth_speed
        % th0 领航者的角度 ldr_azimuth
        % p0 领航者的位置 ldr_lon ldr_lat
        % dx0 dy0 领航者的位置的xy坐标

        % 求控制输入
        [a,b,c,d]=TA(th0(i-1),v0(i-1));
        A=[a,b;c,d];
        u0(i,:)=A*[r0(i);w0(i)];
        % 角度和速度 更新
        th0(i)=th0(i-1)+w0(i)*dt;
        v0(i)=v0(i-1)+r0(i)*dt;
        v00(i,:)=[v0(i)*cos(th0(i)),v0(i)*sin(th0(i))];
        %位置更新
        p0(i,1)=p0(i-1,1)+v00(i,1)*dt;
        p0(i,2)=p0(i-1,2)+v00(i,2)*dt;

        %% 对于第一跟随者

        if (max([abs(v11(i-1,1)-v00(i-1,1)),abs(v11(i-1,2)-v00(i-1,2))])>lmd)
            r1(i)=Faiv(v1(i-1)-v0(i-1))+r0(i);
            w1(i)=Faiv(th1(i-1)-th0(i-1))+w0(i);
        else
            z1(i,1)=p1(i-1,1)-p0(i-1,1)-(dx1-dx0);
            z1(i,2)=p1(i-1,2)-p0(i-1,2)-(dy1-dy0);
            u1(i,1)=u0(i,1)-(v11(i-1,1)-v00(i-1,1)-Faixy(z1(i,1)));
            u1(i,2)=u0(i,2)-(v11(i-1,2)-v00(i-1,2)-Faixy(z1(i,2)));
            [a,b,c,d]=TAinv(th1(i-1),v1(i-1));
            A=[a,b;c,d];
            result=A*u1(i,:)';
            r1(i)=result(1);
            w1(i)=result(2);
        end
        % 速度和位置更新
        th1(i)=th1(i-1)+w1(i)*dt;
        v1(i)=v1(i-1)+r1(i)*dt;
        v11(i,:)=[v1(i)*cos(th1(i)),v1(i)*sin(th1(i))];
        p1(i,1)=p1(i-1,1)+v11(i,1)*dt;
        p1(i,2)=p1(i-1,2)+v11(i,2)*dt;
     */

    arma::vec2 ldr_velocity = Tools::speed2velocity(ldr_speed, ldr_azimuth);
    arma::vec2 velocity = Tools::speed2velocity(this->speed_, this->azimuth_);


    auto deg2rad = [](double deg){
        return deg / 180.0 * arma::datum::pi;
    };

    auto rad2deg = [](double rad){
        return rad / arma::datum::pi * 180.0;
    };

    // 速度分量超过一定数值，就只调整加速度和角速度即可
    auto lmd = 6.0;
    if (std::max(fabs(velocity(0) - ldr_velocity(0)), fabs(velocity(1) - ldr_velocity(1))) > lmd) {

        const auto v0 = ldr_speed;
        const auto r0 = ldr_acceleration;
        const auto v1 = this->speed();
        auto r1 = MathUtilities::Faiv(v1 - v0) + r0;
        this->acceleration_ = r1;

        // 默认角度是角度制
        const auto th1 = this->azimuth();
        const auto th0 = ldr_azimuth;
        const auto w0 = ldr_azimuth_speed;

        // 更换成弧度制
        auto w1 = MathUtilities::Faiv(deg2rad(th1 - th0)) + deg2rad(w0);

        // 再次更换成角度制
        this->azimuth_speed_ = rad2deg(w1);

        this->azimuth_ = th1 + rad2deg(w1) * dt;
        this->speed_ = v1 + r1 * dt;
        this->velocity_ = Tools::speed2velocity(this->speed_, this->azimuth_);
        arma::vec2 v11 = this->velocity_;
        arma::vec2 p1 = v11 * dt;

        double lon1 = 0.0;
        double lat1 = 0.0;
        Tools::xy2lonlat(p1(0), p1(1), this->lon(), this->lat(), lon1, lat1);
        this->lon_ = lon1;
        this->lat_ = lat1;

    } else {

        // 速度分量基本接近了，就可以开始调整相对位置调整队形了，此时相关算法中开始引入相对位置约束量对速度和加速的影响
        /**
            [a,b,c,d]=TA(th0(i-1),v0(i-1));
            A=[a,b;c,d];
            u0(i,:)=A*[r0(i);w0(i)];
            
            z1(i,1)=p1(i-1,1)-p0(i-1,1)-(dx1-dx0);
            z1(i,2)=p1(i-1,2)-p0(i-1,2)-(dy1-dy0);
            u1(i,1)=u0(i,1)-(v11(i-1,1)-v00(i-1,1)-Faixy(z1(i,1)));
            u1(i,2)=u0(i,2)-(v11(i-1,2)-v00(i-1,2)-Faixy(z1(i,2)));
            [a,b,c,d]=TAinv(th1(i-1),v1(i-1));
            A=[a,b;c,d];
            result=A*u1(i,:)';
            r1(i)=result(1);
            w1(i)=result(2);
         */

        /**
         * @brief start_speed
         * 当前实体的速度过低，需要通过领导者速度影响拉起当前跟随者的速度
         */
        auto correct_small_speed = [](double speed, double ldr_speed){
            if (fabs(speed) < 0.001) {
                return ldr_speed * 0.01;
            } else {
                return speed;
            }
        };

        this->speed_ = correct_small_speed(this->speed_, ldr_speed);

        double a0 = 0.0;
        double b0 = 0.0;
        double c0 = 0.0;
        double d0 = 0.0;

        MathUtilities::TA(deg2rad(this->azimuth()), this->speed_, a0, b0, c0, d0);
        arma::mat22 A = {{a0, b0}, {c0, d0}};

        arma::vec2 u0 = A * arma::vec2{ldr_acceleration, ldr_azimuth_speed};

        arma::vec2 z1 = {this->lon() - ldr_lon - formOffsetX, this->lat() - ldr_lat - formOffsetY};
        arma::vec2 u1 = {u0(0) - (velocity(0) - ldr_velocity(0) - MathUtilities::Faixy(z1(0))),
                         u0(1) - (velocity(1) - ldr_velocity(1) - MathUtilities::Faixy(z1(1)))};

        double a1 = 0.0;
        double b1 = 0.0;
        double c1 = 0.0;
        double d1 = 0.0;

        MathUtilities::TAinv(deg2rad(this->azimuth()), this->speed_, a1, b1, c1, d1);
        arma::mat22 A1 = {{a1, b1}, {c1, d1}};
        arma::vec2 result = A1 * u1;
        double r1 = result(0);
        double w1 = result(1);

        this->acceleration_ = r1;
        this->azimuth_speed_ = rad2deg(w1);

        this->azimuth_ = this->azimuth() + w1 * dt;
        this->speed_ = this->speed() + r1 * dt;

        this->velocity_ = Tools::speed2velocity(this->speed_, this->azimuth_);
        arma::vec2 v11 = this->velocity_;
        arma::vec2 p1 = v11 * dt;

        double lon1 = 0.0;
        double lat1 = 0.0;
        Tools::xy2lonlat(p1(0), p1(1), this->lon(), this->lat(), lon1, lat1);
        this->lon_ = lon1;
        this->lat_ = lat1;

    }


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

double GeneralMainPathFollower::MathUtilities::Faiv(double r)
{
    // return -0.5 * (1 - np.exp(-0.5 * r)) / (1 + np.exp(-0.5 * r))
    // exp(709.78271289335) ~ std::numeric_max<double>();
    r = r < -200.0 ? -200.0 : r;
    return -0.5 * (1 - std::exp(-0.5 * r)) / (1 + std::exp(-0.5 * r));
}

double GeneralMainPathFollower::MathUtilities::Faixy(double r)
{
    // return -1.8 * (1 - np.exp(-0.5 * r)) / (1 + np.exp(-0.5 * r))
    // exp(709.78271289335) ~ std::numeric_max<double>();
    r = r < -200.0 ? -200.0 : r;
    return -1.8 * (1 - std::exp(-0.5 * r)) / (1 + std::exp(-0.5 * r));
}

void GeneralMainPathFollower::MathUtilities::TA(double th, double v,
                                                double &a, double &b,
                                                double &c, double &d)
{
    /**
        a = np.cos(th)
        b = -v * np.sin(th)
        c = np.sin(th)
        d = v * np.cos(th)
        return a, b, c, d
     */
    a = std::cos(th);
    b = -v * std::sin(th);
    c = std::sin(th);
    d = v * std::cos(th);
}

void GeneralMainPathFollower::MathUtilities::TAinv(double th, double v,
                                                   double &a, double &b,
                                                   double &c, double &d)
{
    /**
        a = np.cos(th)
        b = np.sin(th)
        c = -np.sin(th) / v
        d = np.cos(th) / v
        return a, b, c, d
     */
    v = fabs(v) < 0.1 ? 0.1 : v;
    a = std::cos(th);
    b = std::sin(th);
    c = -std::sin(th) / v;
    d = std::cos(th) / v;
}

double GeneralMainPathFollower::hgt() const { return hgt_; }

int GeneralMainPathFollower::ref() const { return ref_; }

double GeneralMainPathFollower::roll() const { return roll_; }

double GeneralMainPathFollower::pitch() const { return pitch_; }

double GeneralMainPathFollower::azimuth() const { return azimuth_; }

double GeneralMainPathFollower::speed() const { return speed_; }

double GeneralMainPathFollower::acceleration() const { return acceleration_; }

double GeneralMainPathFollower::azimuth_speed() const { return azimuth_speed_; }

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
