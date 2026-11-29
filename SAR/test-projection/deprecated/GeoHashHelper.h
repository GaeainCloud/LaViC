#ifndef GEOHASHHELPER_H
#define GEOHASHHELPER_H

#include <string>
#include <armadillo>
#include "geohash-master/geohash.h"

namespace sar {


class GeoHashHelper
{
public:
    GeoHashHelper();
    static void toGeoHash(double lon, double lat, int level, std::string& geohash_encoded);
    static void fromGeoHash(const std::string& geohash_decoded, double& lon, double& lat, int& level);
};

class Tools;
class Location;


class Tools
{
public:
    static double lonlat_distance(double lon1,
                                  double lat1,
                                  double lon2,
                                  double lat2);
    static double lonlatalt_distance(double lon1,
                                     double lat1,
                                     double alt1,
                                     double lon2,
                                     double lat2,
                                     double alt2);
    static double lonlatalt_distance(Location loc1,
                                     Location loc2);

    static void lonlat2xy(double loni, double lati,
                          double origin_loni,
                          double origin_lati,
                          double &x,
                          double &y);

    static void xy2lonlat(double x, double y,
                          double origin_loni, double origin_lati,
                          double &loni, double &lati);

    /**
         * @brief translate_lon_lat
         * @param lonref, longitude reference
         * @param latref, latitude reference
         * @param transdist, translation distance
         * @param direction, direction ranges continuously and in period
         *                   North 0, East 90deg, South 180deg, West 270deg, for reference
         * @param lon, result longitude
         * @param lat, result latitude
         */
    static void lonlat_translate(const double lonref,
                                 const double latref,
                                 const double transdist,
                                 const double direction,
                                 double &lon,
                                 double &lat);

    /**
         * @brief lonlat_rotate
         * 按照lonref/latref参考点旋转lon/lat一个theta角度，逆时针为正，到lonr/latr
         * @param lonref
         * @param latref
         * @param lon
         * @param lat
         * @param theta
         * @param lonr
         * @param latr
         */
    static void lonlat_rotate(const double lonref,
                              const double latref,
                              const double lon,
                              const double lat,
                              const double theta,
                              double &lonr,
                              double &latr);

    /**
         * @brief azimuth2angle
         * @param azimuth azimuth 0~360
         * @return 0~360 convert to angle in degree for xy frame angle
         */
    static double azimuth2angle(double azimuth_dgr);

    /**
         * @brief angle2azimuth
         * @param angle_dgr angle in degree
         * @return angle in degree to 0~360 azimuth
         */
    static double angle2azimuth(double angle_dgr);

private:
    static double longitude_scale(double lat);
};

class Location
{
public:
    // 默认构造函数
    Location();
    Location(double lon, double lat, double alt);

    void get(double &lon, double &lat, double &alt) const;
    void set(double lon, double lat, double alt);

    void toPosition(const Location &refLoc, arma::vec3 &pos) const;

    void fromPosition(const Location &refLoc, const arma::vec3 &pos);

    void fromLocation(const Location &refLoc);

    static double distance(const Location &loc1, const Location &loc2);
    static bool appoxVicinity(const Location &loc1, const Location &loc2, double epsilon);

    double lon_;
    double lat_;
    double alt_;
};


}


#endif // GEOHASHHELPER_H
