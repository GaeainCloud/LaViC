#include "GeoHashHelper.h"

namespace sar {


GeoHashHelper::GeoHashHelper() {}

// reference: https://github.com/skeeto/geohash/tree/master
void GeoHashHelper::toGeoHash(double lon, double lat, int level,
                              std::string& geohash_encoded) {
    auto buffer = new char[level + 1];
    geohash_encode(buffer, lat, lon);
    geohash_encoded = std::string(buffer);
    delete[] buffer;
}

void GeoHashHelper::fromGeoHash(const std::string& geohash_decoded, double& lon,
                                double& lat, int& level) {
    level = geohash_decoded.size();
    geohash_decode(&lat, &lon, geohash_decoded.data(), level);
}

}


sar::Location::Location() : lon_(0.0), lat_(0.0), alt_(0.0) {}

sar::Location::Location(double lon, double lat, double alt)
    : lon_(lon), lat_(lat), alt_(alt) {}

void sar::Location::get(double &lon, double &lat, double &alt) const
{
    lon = lon_;
    lat = lat_;
    alt = alt_;
}

void sar::Location::set(double lon, double lat, double alt)
{
    lon_ = lon;
    lat_ = lat;
    alt_ = alt;
}

void sar::Location::toPosition(const sar::Location &refLoc, arma::vec3 &pos) const
{
    Tools::lonlat2xy(lon_, lat_, refLoc.lon_, refLoc.lat_, pos(0), pos(1));
    pos(2) = alt_;
}

void sar::Location::fromPosition(const sar::Location &refLoc, const arma::vec3 &pos)
{
    Tools::xy2lonlat(pos(0), pos(1), refLoc.lon_, refLoc.lat_, lon_, lat_);
    alt_ = pos(2);
}

void sar::Location::fromLocation(const sar::Location &refLoc) {
    lon_ = refLoc.lon_;
    lat_ = refLoc.lat_;
    alt_ = refLoc.alt_;
}

namespace sar {



double Tools::lonlat_distance(double lon1, double lat1, double lon2, double lat2)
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

double Tools::lonlatalt_distance(double lon1, double lat1, double alt1, double lon2, double lat2, double alt2)
{
    auto distance = lonlat_distance(lon1, lat1, lon2, lat2);
    auto delta_alt = alt2 - alt1;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

double Tools::lonlatalt_distance(Location loc1, Location loc2)
{
    auto distance = lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto delta_alt = loc2.alt_ - loc1.alt_;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

void Tools::lonlat2xy(double loni, double lati,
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

    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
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

void Tools::xy2lonlat(double x, double y,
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

    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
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

void Tools::lonlat_translate(const double lonref,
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

void Tools::lonlat_rotate(const double lonref,
                                                const double latref,
                                                const double lon,
                                                const double lat,
                                                const double theta,
                                                double &lonr,
                                                double &latr)
{
    auto rotate_theta_3d = [](arma::vec3 n, double theta) -> arma::mat33{
        // references: google report with ID: ADA484864
        const double& n1 = n(0);
        const double& n2 = n(1);
        const double& n3 = n(2);
        arma::mat33 ncross;
        ncross << 0.0 << -n3 <<  n2 << arma::endr
               << n3  << 0.0 << -n1 << arma::endr
               << -n2 <<  n1 << 0.0 << arma::endr;
        const arma::mat33 part1 = (1 - cos(theta)) * n * n.t();
        const arma::mat33 part2 = cos(theta) * arma::eye(3, 3);
        const arma::mat33 part3 = sin(theta) * ncross;
        return part1 + part2 + part3;
    };

    auto rotate_theta_2d = [&rotate_theta_3d](arma::vec2 v0, double theta) -> arma::vec2{
        arma::vec3 n = {0,0,1};
        arma::mat33 rot = rotate_theta_3d(n, theta);
        arma::vec3 vorig = {v0(0), v0(1), 0};
        arma::vec3 vrot = rot * vorig;
        arma::vec2 vres = {vrot(0), vrot(1)};
        return vres;
    };

    if (fabs(lonref - lon) < 1E-12 && fabs(latref - lat) < 1E-12) {
        return;
    }

    double x = 0.0;
    double y = 0.0;
    lonlat2xy(lon, lat, lonref, latref, x, y);

    arma::vec2 xy = rotate_theta_2d(arma::vec2({x, y}), theta / 180.0 * arma::datum::pi);

    // xy to lonlat
    xy2lonlat(xy(0), xy(1), lonref, latref, lonr, latr);
}

double Tools::azimuth2angle(double azimuth_dgr)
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

double Tools::angle2azimuth(double angle_dgr)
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

double Tools::longitude_scale(double lat)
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

double Location::distance(const Location &loc1, const Location &loc2)
{
    auto dist = Tools::lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto altd = fabs(loc1.alt_ - loc2.alt_);
    return std::sqrt(dist * dist + altd * altd);
}

bool Location::appoxVicinity(const Location &loc1,
                                                   const Location &loc2,
                                                   double epsilon)
{
    if (fabs(epsilon) > 1E-6)
    {
        epsilon = 1E-6;
    }
    return Location::distance(loc1, loc2) < fabs(epsilon);
}

}
