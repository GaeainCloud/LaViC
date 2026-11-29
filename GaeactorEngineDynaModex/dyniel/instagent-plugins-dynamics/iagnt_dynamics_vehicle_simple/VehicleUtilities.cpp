#include "VehicleUtilities.h"
#include <armadillo>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

VehicleUtilities::VehicleUtilities() {}

void VehicleUtilities::lonlat2xy(double loni, double lati, double origin_loni, double origin_lati, double &x, double &y)
{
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

void VehicleUtilities::xy2lonlat(double x, double y, double origin_loni, double origin_lati, double &loni, double &lati)
{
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

double VehicleUtilities::radiansToDegrees(double radians)
{
    double degrees = radians * 180.0 / M_PI;
    // 规范到0-360范围
    degrees = fmod(degrees, 360.0);
    if (degrees < 0) degrees += 360.0;
    return degrees;
}
