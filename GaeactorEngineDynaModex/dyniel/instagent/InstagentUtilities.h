#ifndef INSTAGENTUTILITIES_H
#define INSTAGENTUTILITIES_H

#include "instagent_export_globals.h"
#include <cmath>
#include <armadillo>
#include <QList>

namespace iagnt {

class INSTAGENT_EXPORT InstagentUtilities
{
public:
    InstagentUtilities();

    static double lonlat_distance(double lon1,
                                  double lat1,
                                  double lon2,
                                  double lat2);

    static void lonlat2xy(double loni, double lati,
                          double origin_loni,
                          double origin_lati,
                          double &x,
                          double &y);

    /**
     * @brief xy2lonlat
     * 笛卡尔坐标转换为球形经纬度
     * @param x, w.r.t. latitude
     * @param y, w.r.t. longitude
     * @param origin_loni
     * @param origin_lati
     * @param loni
     * @param lati
     */
    static void xy2lonlat(double x,double y,
                          double origin_loni,double origin_lati,
                          double &loni,double &lati);

    double erf(double x);

    /**
     * @brief transition
     * @param xmin transition(xmin) = 0
     * @param xmax transition(xmax) = 1
     * @param x    transition(x) = value in [0, 1]
     * @return
     */
    double transit(double xmin, double xmax, double x);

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
    static void translate_lon_lat(const double lonref,
                                  const double latref,
                                  const double transdist,
                                  const double direction,
                                  double& lon,
                                  double& lat);

    /**
     * @brief translate_lon_lat_hgt
     * translate the lon/lat/hgt w.r.t. the pitch and azimuth to a new lon/lat/hgt
     * @param lonref, longitude in reference, in deg
     * @param latref, latitude in reference, in deg
     * @param hgtref, height in reference, in meter
     * @param length, the length from lonref/latref/hgtref to target
     * @param pitch, pitch angle, in degree, -90~90 degrees
     * @param azimuth, azimuth angle in degree, 0~360 degrees
     * @param lon, the longitude returned, in degree
     * @param lat, the latitude returned, in degree
     * @param hgt, the height returned, in meter
     */
    static void translate_lon_lat_hgt(const double lonref,
                                      const double latref,
                                      const double hgtref,
                                      const double length,
                                      const double pitch,
                                      const double azimuth,
                                      double& lon,
                                      double& lat,
                                      double& hgt);

    /**
     * @brief rotate_lon_lat
     * @param lonref
     * @param latref
     * @param lon
     * @param lat
     * @param theta, in degree
     * @param lonr
     * @param latr
     */
    static void rotate_lon_lat(const double lonref,
                               const double latref,
                               const double lon,
                               const double lat,
                               const double theta,
                               double& lonr,
                               double& latr);

    /**
     * @brief lonlat_direction
     * 给定两个经纬度点，求解第第一个点指向第二个点构成的经纬度向量的方向
     * @param lon1, 第一点经度，单位°
     * @param lat1, 第一点纬度，单位°
     * @param lon2, 第二点经度，单位°
     * @param lat2, 第二点纬度，单位°
     * @return direction, 方向变化连续
     *              North 0
     *              East  90  deg
     *              South 180 deg
     *              West  270 deg
     */
    static double lonlat_direction(const double lon1,
                                   const double lat1,
                                   const double lon2,
                                   const double lat2);

    static double lonlat_pitch(const double lon1,
                               const double lat1,
                               const double hgt1,
                               const double lon2,
                               const double lat2,
                               const double hgt2
                               );

    static double lonlat_azimuth(const double lon1,
                                 const double lat1,
                                 const double lon2,
                                 const double lat2);

    /**
     * @brief yaw2azimuth
     * @param yaw, ranges [-pi,pi]
     * atan2 computed angle of dy,dx along x,y coordinates
     * converted to an azimuth [0, 2*pi]
     * @return
     */
    static double yaw2azimuth(double yaw);

    /**
     * @brief lonlat_intersection
     * given two lon/lat points, find the intersection point of the two lon/lat lines
     * @param lon1
     * @param lat1
     * @param lon2
     * @param lat2
     * @param lon3
     * @param lat3
     * @param lon4
     * @param lat4
     * @param loninter
     * @param latinter
     * @return true if success, false otherwise
     */
    static bool lonlat_intersection(const double lon1,
                                    const double lat1,
                                    const double lon2,
                                    const double lat2,
                                    const double lon3,
                                    const double lat3,
                                    const double lon4,
                                    const double lat4,
                                    double& loninter,
                                    double& latinter);

    /**
     * @brief lonlat_intersection
     * 用法跟上面不带u参数的类似，u参数的意义是交点相对于lonlat12和lonlat34的线段，交点位于线段的什么相对位置
     *
     * @param lon1
     * @param lat1
     * @param lon2
     * @param lat2
     * @param lon3
     * @param lat3
     * @param lon4
     * @param lat4
     * @param loninter
     * @param latinter
     * @param u12
     *      u12 < 0, 说明交点位于lonlat12方向相反的向量延长线上
     *      u12 >= 0 && <= 1, 说明交点位于lonlat12线段上
     *      u12 > 1, 说明交点位于lonlat12方向相同的向量延长线上
     * @param u34
     *      u34 < 0, 说明交点位于lonlat34方向相反的向量延长线上
     *      u34 >= 0 && <= 1, 说明交点位于lonlat34线段上
     *      u34 > 1, 说明交点位于lonlat34方向相同的向量延长线上
     * @return
     */
    static bool lonlat_intersection(const double lon1,
                                    const double lat1,
                                    const double lon2,
                                    const double lat2,
                                    const double lon3,
                                    const double lat3,
                                    const double lon4,
                                    const double lat4,
                                    double& loninter,
                                    double& latinter,
                                    double& u12,
                                    double& u34);

    /**
     * @brief lonlat_angle_m360_p360
     * 求解给定经纬度两个向量之间的夹角，取值范围是-360~360
     * 向量1转到向量2需要转动的角度，右手定则逆时针为正，顺时针为负
     * @param lon1
     * @param lat1
     * @param lon2
     * @param lat2
     * @param lon3
     * @param lat3
     * @param lon4
     * @param lat4
     * @return angle in degree
     */
    static double lonlat_angle_m360_p360(const double lon1,
                                         const double lat1,
                                         const double lon2,
                                         const double lat2,
                                         const double lon3,
                                         const double lat3,
                                         const double lon4,
                                         const double lat4);

    /**
     * @brief lonlat_angle_m180_p180
     * 求解给定经纬度两个向量之间的夹角
     * @param lon1
     * @param lat1
     * @param lon2
     * @param lat2
     * @param lon3
     * @param lat3
     * @param lon4
     * @param lat4
     * @return angle in degree
     */
    static double lonlat_angle_m180_p180(const double lon1,
                                         const double lat1,
                                         const double lon2,
                                         const double lat2,
                                         const double lon3,
                                         const double lat3,
                                         const double lon4,
                                         const double lat4);

    /**
     * @brief lonlat_spline
     * lon0/lat0->lon0x/lat0x构造一个向量，向量延伸到vectorlength长度到lon1/lat1点
     * lonN/latN->lonNx/latNx构造一个向量，向量反向延伸到vectorlength长度到lonM/latM点
     * 构造0,1,M,N四个点，这四个点按照顺序和长度构造曲线参数t的取值
     * @param lon0
     * @param lat0
     * @param lon0x
     * @param lat0x
     * @param lonE
     * @param latE
     * @param lonEx
     * @param latEx
     * @param vectorlength
     * @param nsamples
     * @param path
     * 使用三次样条构造计算的样条路径点
     */
    static void lonlat_spline(const double lon0,
                              const double lat0,
                              const double lon0x,
                              const double lat0x,
                              const double lonN,
                              const double latN,
                              const double lonNx,
                              const double latNx,
                              const double vectorlength,
                              int nsamples,
                              QList<arma::vec2>& path,
                              QList<double>& azimuths);

    /**
     * @brief barycentric_interpolation
     * barycentric interpolation, natural robust for extrapolation is also supported.
     * @param x, the x samples
     * @param y, the y samples
     * @param xi, the given x
     * @return the interpolate y
     */
    static double barycentric_interpolation(const arma::vec& x,
                                            const arma::vec& y,
                                            const double xi);

    /**
     * @brief barycentric_interpolation
     * barycentric interpolation, natural robust for extrapolation is also supported.
     * @param x, the x samples
     * @param y, the y samples
     * @param xi, the given x
     * @return the interpolate y
     */
    static arma::vec barycentric_interpolation(const arma::vec& x,
                                               const arma::vec& y,
                                               const arma::vec& xi);

    /**
     * @brief agent_attitude_to_fieldmedia_attitude
     * @param roll
     * @param pitch
     * @param azimuth
     * @param rroll
     * @param rpitch
     * @param razimuth
     */
    static void agent_attitude_to_fieldmedia_attitude(const double roll,
                                                      const double pitch,
                                                      const double azimuth,
                                                      double& rroll,
                                                      double& rpitch,
                                                      double& razimuth);

    /**
     * @brief canonical_direction_0_360
     * convert any direction angle into [0 ~ 360]
     * @param direction, could be any direction angle, angles less than 0 and greater
     *  than 360 will be accepted as well
     * @return
     */
    static double canonical_direction_0_360(double direction);

    /**
     * @brief sampling_on_circle
     * generate sampling points on circle
     * @param clon
     * @param clat
     * @param radius
     * @param samples
     * @return
     */
    static void sampling_on_circle(double clon,
                                   double clat,
                                   double radius,
                                   std::vector<arma::vec2> &samples);

    /**
     * @brief sample_2point_bound_points
     * link p0 and pe to get a distance D
     * get the center of p0 and pe as Center
     * use ndiameter * D as the radius to draw a circle
     * sampling on the circle to get a default bound points
     *
     * @param p0lon
     * @param p0lat
     * @param pelon
     * @param pelat
     * @param ndiameter
     * @param nsamples
     * @param samples
     *
     */
    static void sample_2point_bound_points(double p0lon,
                                           double p0lat,
                                           double pelon,
                                           double pelat,
                                           int ndiameter,
                                           int nsamples,
                                           std::vector<arma::vec2> &samples);

    /**
     * @brief sampling_on_arc
     * geneate sampling points on arc
     * + the center point
     * @param clon
     * @param clat
     * @param radius
     * @param azimuth1, in degrees
     * start azimuth, North 0, East 90deg, South 180deg, West 270deg, for reference
     * @param azimuth2, in degrees
     * end   azimuth, North 0, East 90deg, South 180deg, West 270deg, for reference
     *
     * NOTE:
     * azimuth1 should be less than azimuth2, azimuth1 could be less than zero
     *
     * @param samples
     * @return open loop as polygon, the first and last points are not equal
     */
    static void sampling_on_arc(double clon,
                                double clat,
                                double radius,
                                double azimuth1,
                                double azimuth2,
                                std::vector<arma::vec2> &samples);

    /**
     * @brief sampling_on_fan
     * contains all points generated by sampling_on_arc(clon, clat, radius, azimuth1, azimuth2)
     * + the center point
     * @param clon
     * @param clat
     * @param radius
     * @param azimuth1, in degrees
     * start azimuth, North 0, East 90deg, South 180deg, West 270deg, for reference
     * @param azimuth2, in degrees
     * end   azimuth, North 0, East 90deg, South 180deg, West 270deg, for reference
     * @param samples
     * @return close loop as polygon, the last and first sample point are equal
     */
    static void sampling_on_fan(double clon,
                                double clat,
                                double radius,
                                double azimuth1,
                                double azimuth2,
                                std::vector<arma::vec2> &samples);

    /**
     * @brief sampline_on_ring_sector
     * generate coordinates with radius1 and radius2, azimuth1~azimuth2
     * if inner_radius < outer_radius, radius2 will changed to 0.1*radius1
     * @param clon
     * @param clat
     * @param inner_radius
     * @param outer_radius
     * @param azimuth1
     * @param azimuth2
     * @param samples
     */
    static void sampling_on_ring_sector(double clon,
                                        double clat,
                                        double inner_radius,
                                        double outer_radius,
                                        double azimuth1,
                                        double azimuth2,
                                        std::vector<arma::vec2> &samples);

    static float get_SAMPLING_PER_DEGREE();

    /**
     * @brief rotate_theta
     * construct rotation matrix w.r.t vector n, with rotation angle of theta
     * e.g.
     * n = [0,1,0]
     * theta = pi / 2
     * x = [2,0,0]
     * m = rotate_theta(n, theta)
     * x' = m * x;
     * x == [-2,0,0]
     * @param n
     * @param theta in radius
     * @return
     */
    static arma::mat33 rotate_theta(arma::vec3 n, double theta);

    /**
     * @brief rotate_theta
     * rotation axis n, w.r.t theta, right-hand-rule positive, otherwise negative
     *
     * ^ v
     * |
     * |
     * -<--*  +pi/2 (theta)
     * |   |
     * +----------> v0
     * |   |
     * -<--*  -pi/2 (theta)
     * |
     * |
     *
     * @param v0
     * @param theta in radius
     * @return
     */
    static arma::vec2 rotate_theta(arma::vec2 v0, double theta);

private:

    static double longitude_scale(double lat);

private:

    static const float LATLON_TO_CM;
    static const int SAMPLING_SEGMENTS_ON_CIRCLE;
    static const float SAMPLING_PER_DEGREE;

};


}



#endif // INSTAGENTUTILITIES_H
