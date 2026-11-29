#include "InstagentUtilities.h"
#include <armadillo>
#include <spline.hpp>

float const iagnt::InstagentUtilities::LATLON_TO_CM = 1.113195f;
int const iagnt::InstagentUtilities::SAMPLING_SEGMENTS_ON_CIRCLE = 64;
float const iagnt::InstagentUtilities::SAMPLING_PER_DEGREE = SAMPLING_SEGMENTS_ON_CIRCLE / 360.0;

double iagnt::InstagentUtilities::lonlat_distance(double lon1,
                                                double lat1,
                                                double lon2,
                                                double lat2)
{
    if (fabs(lon1 - lon2) < 1E-8 && fabs(lat1 - lat2) < 1E-8) {
        return 0.0; // locations are too close to each other
    }

    double x2 = 0.0;
    double y2 = 0.0;

    // compute the (lon2, lat2) coordinate w.r.t. (lon1, lat1)
    lonlat2xy(lon2, lat2, lon1, lat1, x2, y2);

    arma::vec2 v;
    v << x2 << y2 << arma::endr;

    auto length = arma::norm(v, 2);

    return length;
}

void iagnt::InstagentUtilities::lonlat2xy(double loni,
                                        double lati,
                                        double origin_loni,
                                        double origin_lati,
                                        double &x,
                                        double &y)
{
    //单位为m
    //    int lati_int=lati*1e7;
    //    int lonti_int=lonti*1e7;
    //    int origin_lonti_int=origin_lonti*1e7;
    //    int origin_lati_int=origin_lati*1e7;
    double lati_int=lati*1e7;
    double loni_int=loni*1e7;
    double origin_loni_int=origin_loni*1e7;
    double origin_lati_int=origin_lati*1e7;
    x=(lati_int-origin_lati_int) * LATLON_TO_CM/100.0;
    y=(loni_int-origin_loni_int) * LATLON_TO_CM*longitude_scale(origin_lati)/100.0;
}

void iagnt::InstagentUtilities::xy2lonlat(double x, double y,
                                          double origin_loni, double origin_lati,
                                          double &loni, double &lati)
{
    // dx dy 单位为米 origin_lati、origin_lonti、lati、lonti单位为度
    double dlati = 0.0;
    double dloni = 0.0;

    dlati=x*100/LATLON_TO_CM;
    dloni=y*100/LATLON_TO_CM/longitude_scale(origin_lati);
    lati=(origin_lati*1.0e7+dlati)/1.0e7;
    loni=(origin_loni*1.0e7+dloni)/1.0e7;
}

double iagnt::InstagentUtilities::erf(double x) {
    // erf(x) = 2/sqrt(pi) * integral from 0 to x of exp(-t^2) dt
    const double sqrt_pi = 1.77245385090551602729816748334;
    double integral = 0.0;
    double dx = 0.001;
    for (double t = 0; t <= x; t += dx) {
        integral += std::exp(-t*t) * dx;
    }
    return sqrt_pi/2 * integral;
}

double iagnt::InstagentUtilities::transit(double xmin, double xmax, double x)
{
    auto origin = (xmax + xmin) / 2.0;
    auto scale  = fabs(xmax - xmin) / 2.0;
    x = x < xmin ? xmin : x;
    x = x > xmax ? xmax : x;
    auto ex = (x - origin) / scale;
    // ex should be in [-1, 1]
    auto r = erf(ex); // return value from -1 to 1
    return (r + 1) * 0.5; // return value to [0, 1]
}

void iagnt::InstagentUtilities::translate_lon_lat(const double lonref, const double latref, const double transdist, const double direction, double &lon, double &lat)
{
    if (transdist <= 0) {
        lon = lonref;
        lat = latref;
        return;
    }

    /**
     * direction  :  complex angle
     * N: 0   deg -->  pi/2
     * E: 90  deg -->  0
     * S: 180 deg --> -pi/2
     * W: 270 deg --> -pi
     * N-:360 deg --> -3pi/2
     *
     * leads to linear relation:
     * complex angle = (-pi/180) * direction + pi/2
     *
     */
    auto angle = (-arma::datum::pi / 180.0 * direction) + arma::datum::pi / 2.0;

    // unit directional complex
    double ux = transdist * cos(angle);
    double uy = transdist * sin(angle);

    xy2lonlat(uy, ux, lonref, latref, lon, lat);

    return;
}

void iagnt::InstagentUtilities::translate_lon_lat_hgt(const double lonref,
                                                      const double latref,
                                                      const double hgtref,
                                                      const double length,
                                                      const double pitch,
                                                      const double azimuth,
                                                      double &lon,
                                                      double &lat,
                                                      double &hgt)
{
    auto dhgt = length * sin(pitch / 180.0 * arma::datum::pi);
    hgt = hgtref + dhgt;
    auto ddst = length * cos(pitch / 180.0 * arma::datum::pi);
    iagnt::InstagentUtilities::translate_lon_lat(lonref,
                                                 latref,
                                                 ddst,
                                                 azimuth,
                                                 lon,
                                                 lat);
}

void iagnt::InstagentUtilities::rotate_lon_lat(const double lonref,
                                               const double latref,
                                               const double lon,
                                               const double lat,
                                               const double theta,
                                               double &lonr,
                                               double &latr)
{
    if (fabs(lonref - lon) < 1E-12 && fabs(latref - lat) < 1E-12) {
        return;
    }
    double x = 0.0;
    double y = 0.0;
    lonlat2xy(lon, lat, lonref, latref, x, y);
    // 0      90     180       270     360-    theta
    // 0      -90    -180      -270    -360    -theta
    // 90     0      -90       -180    90      -theta + 90
    // pi/2   0      -pi/2     -pi     pi/2
    auto theta0 = -theta;
//    auto theta0 = -theta + 90;
//    if (theta0 < -180) {
//        theta0 = theta0 + 360;
//    }
    arma::vec2 xy = rotate_theta(arma::vec2({x, y}), theta0 / 180.0 * arma::datum::pi);
    // xy to lonlat
    xy2lonlat(xy(0), xy(1), lonref, latref, lonr, latr);
    int cc = 0;
    cc = 1;
}

double iagnt::InstagentUtilities::lonlat_direction(const double lon1, const double lat1,
                                                   const double lon2, const double lat2)
{
    // reference:
    // https://www.igismap.com/formula-to-find-bearing-or-heading-angle-between-two-points-latitude-longitude/

    auto d2r = arma::datum::pi / 180.0;

    auto lona = lon1 * d2r;
    auto lata = lat1 * d2r;

    auto lonb = lon2 * d2r;
    auto latb = lat2 * d2r;

    auto X = cos(latb) * sin(lonb - lona);
    auto Y = cos(lata) * sin(latb) - sin(lata) * cos(latb) * cos(lonb - lona);

    auto beta = atan2(X, Y);

    auto result = beta / d2r;

    return canonical_direction_0_360(result);
}

double iagnt::InstagentUtilities::lonlat_pitch(const double lon1,
                                               const double lat1,
                                               const double hgt1,
                                               const double lon2,
                                               const double lat2,
                                               const double hgt2)
{
    double pitch = 0.0;
    // get pitch
    auto dist = iagnt::InstagentUtilities::lonlat_distance(lon1,
                                                           lat1,
                                                           lon2,
                                                           lat2);

    if (fabs(dist) > 1E-20) {
        auto dhgt = hgt2 - hgt1;
        pitch = atan2(dhgt, dist);
    } else {
        pitch = 0;
    }
    return pitch / arma::datum::pi * 180.0;
}

double iagnt::InstagentUtilities::lonlat_azimuth(const double lon1,
                                                 const double lat1,
                                                 const double lon2,
                                                 const double lat2)
{    // get azimuth
    double azimuth = iagnt::InstagentUtilities::lonlat_direction(lon1,
                                                                 lat1,
                                                                 lon2,
                                                                 lat2);

    return azimuth;

}

double iagnt::InstagentUtilities::yaw2azimuth(double yaw)
{
    auto a = yaw - arma::datum::pi / 2.0;
    if (a < 0.0) {
        return -a;
    } else {
        return 2.0 * arma::datum::pi - a;
    }
}


bool iagnt::InstagentUtilities::lonlat_intersection(const double lon1, const double lat1,
                                                    const double lon2, const double lat2, 
                                                    const double lon3, const double lat3, 
                                                    const double lon4, const double lat4, 
                                                    double &loninter, double &latinter)
{
    auto u12 = 0.0;
    auto u34 = 0.0;
    return lonlat_intersection(lon1, lat1, lon2, lat2, lon3, lat3, lon4, lat4, loninter, latinter, u12, u34);
}

bool iagnt::InstagentUtilities::lonlat_intersection(const double lon1,
                                                    const double lat1,
                                                    const double lon2,
                                                    const double lat2,
                                                    const double lon3,
                                                    const double lat3,
                                                    const double lon4,
                                                    const double lat4,
                                                    double &loninter,
                                                    double &latinter,
                                                    double &u12,
                                                    double &u34)
{
    // compute the mean lon/lat as reference lon/lat
    auto lonref = (lon1 + lon2 + lon3 + lon4) / 4.0;
    auto latref = (lat1 + lat2 + lat3 + lat4) / 4.0;
    // reference:
    // https://stackoverflow.com/questions/563198/how-do-you-detect-where-two-line-segments-intersect

    double x1 = 0.0;
    double y1 = 0.0;
    lonlat2xy(lon1, lat1, lonref, latref, x1, y1);

    double x2 = 0.0;
    double y2 = 0.0;
    lonlat2xy(lon2, lat2, lonref, latref, x2, y2);

    double x3 = 0.0;
    double y3 = 0.0;
    lonlat2xy(lon3, lat3, lonref, latref, x3, y3);

    double x4 = 0.0;
    double y4 = 0.0;
    lonlat2xy(lon4, lat4, lonref, latref, x4, y4);

    // build vectors
    arma::vec2 v1 = {x2 - x1, y2 - y1};
    arma::vec2 v2 = {x4 - x3, y4 - y3};

    // compute the intersection point of the two vectors
    // Assume v1 and v2 are vectors representing the directions of the lines,
    // and p1 and p3 are points on the lines.

    // Compute the determinant of the direction vectors
    double det = v1(0) * v2(1) - v1(1) * v2(0);

    if (std::abs(det) < 1e-8) {
        return false; // The lines are parallel
    }

    arma::vec2 p1 = {x1, y1};
    arma::vec2 p3 = {x3, y3};

    // Compute the parameter t along the line defined by p1 and v1 at which the intersection occurs
    u12 = ((p3(0) - p1(0)) * v2(1) - (p3(1) - p1(1)) * v2(0)) / det;
    u34 = ((p3(0) - p1(0)) * v1(1) - (p3(1) - p1(1)) * v1(0)) / det;

    // Compute the intersection point
    arma::vec2 pinter = p1 + u12 * v1;

    // convert the intersection point back to lon/lat
    xy2lonlat(pinter(0), pinter(1), lonref, latref, loninter, latinter);

    return true;
}

double iagnt::InstagentUtilities::lonlat_angle_m360_p360(const double lon1, const double lat1,
                                                         const double lon2, const double lat2,
                                                         const double lon3, const double lat3,
                                                         const double lon4, const double lat4)
{
    // compute the mean lon/lat as reference lon/lat
    auto lonref = (lon1 + lon2 + lon3 + lon4) / 4.0;
    auto latref = (lat1 + lat2 + lat3 + lat4) / 4.0;

    double x1 = 0.0;
    double y1 = 0.0;
    lonlat2xy(lon1, lat1, lonref, latref, x1, y1);

    double x2 = 0.0;
    double y2 = 0.0;
    lonlat2xy(lon2, lat2, lonref, latref, x2, y2);

    double x3 = 0.0;
    double y3 = 0.0;
    lonlat2xy(lon3, lat3, lonref, latref, x3, y3);

    double x4 = 0.0;
    double y4 = 0.0;
    lonlat2xy(lon4, lat4, lonref, latref, x4, y4);

    // build vectors
    arma::vec2 v1 = {x2 - x1, y2 - y1};
    arma::vec2 v2 = {x4 - x3, y4 - y3};

    // get the angle of the two vectors
    auto angle1 = atan2(v1(1), v1(0));
    auto angle2 = atan2(v2(1), v2(0));

    // get the angle between the two vectors
    auto angle = angle2 - angle1;

    // convert the angle to degree
    return angle / arma::datum::pi * 180.0;
}

double iagnt::InstagentUtilities::lonlat_angle_m180_p180(const double lon1,
                                                         const double lat1,
                                                         const double lon2,
                                                         const double lat2,
                                                         const double lon3,
                                                         const double lat3,
                                                         const double lon4,
                                                         const double lat4)
{
    // compute the mean lon/lat as reference lon/lat
    auto lonref = (lon1 + lon2 + lon3 + lon4) / 4.0;
    auto latref = (lat1 + lat2 + lat3 + lat4) / 4.0;

    double x1 = 0.0;
    double y1 = 0.0;
    lonlat2xy(lon1, lat1, lonref, latref, x1, y1);

    double x2 = 0.0;
    double y2 = 0.0;
    lonlat2xy(lon2, lat2, lonref, latref, x2, y2);

    double x3 = 0.0;
    double y3 = 0.0;
    lonlat2xy(lon3, lat3, lonref, latref, x3, y3);

    double x4 = 0.0;
    double y4 = 0.0;
    lonlat2xy(lon4, lat4, lonref, latref, x4, y4);

    // build vectors
    arma::vec2 v1 = {x2 - x1, y2 - y1};
    arma::vec2 v2 = {x4 - x3, y4 - y3};

    // use vector cross product to get the angle between the two vectors
    auto cross = v1(0) * v2(1) - v1(1) * v2(0);
    auto dot = v1(0) * v2(0) + v1(1) * v2(1);
    auto angle = atan2(cross, dot);

    // convert the angle to degree
    return angle / arma::datum::pi * 180.0;
}

void iagnt::InstagentUtilities::lonlat_spline(const double lon0, const double lat0,
                                              const double lon0x, const double lat0x,
                                              const double lonN, const double latN,
                                              const double lonNx, const double latNx,
                                              const double vectorlength,
                                              int nsamples,
                                              QList<arma::vec2> &path,
                                              QList<double>& azimuths)
{
    // compute the mean lon/lat as reference lon/lat
    auto lonref = (lon0 + lon0x + lonN + lonNx) / 4.0;
    auto latref = (lat0 + lat0x + latN + latNx) / 4.0;

    double x0 = 0.0;
    double y0 = 0.0;
    lonlat2xy(lon0, lat0, lonref, latref, x0, y0);

    double x0x = 0.0;
    double y0x = 0.0;
    lonlat2xy(lon0x, lat0x, lonref, latref, x0x, y0x);

    double xN = 0.0;
    double yN = 0.0;
    lonlat2xy(lonN, latN, lonref, latref, xN, yN);

    double xNx = 0.0;
    double yNx = 0.0;
    lonlat2xy(lonNx, latNx, lonref, latref, xNx, yNx);

    // build vectors
    arma::vec2 v0 = {x0x - x0, y0x - y0};
    arma::vec2 vN = {xNx - xN, yNx - yN};

    // get the length of the vectors
    auto length0 = arma::norm(v0, 2);
    auto lengthN = arma::norm(vN, 2);

    // get the unit vectors
    v0 = v0 / length0;
    vN = vN / lengthN;

    // get x1, y1
    double x1 = x0 + v0(0) * vectorlength;
    double y1 = y0 + v0(1) * vectorlength;

    // get xM, yM
    double xM = xN - vN(0) * vectorlength;
    double yM = yN - vN(1) * vectorlength;

    // get the control points
    std::vector<double> x = {x0, x1, xM, xN};
    std::vector<double> y = {y0, y1, yM, yN};
    std::vector<double> t = {0.0, 0.0, 0.0, 0.0};

    // update the t with the length of the control points
    t[1] = std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0));
    t[2] = std::sqrt((xM - x1) * (xM - x1) + (yM - y1) * (yM - y1)) + t[1];
    t[3] = std::sqrt((xN - xM) * (xN - xM) + (yN - yM) * (yN - yM)) + t[2];

    // tmax
    auto tmax = t[3];

    // make the cublic spline
    // Spline interpolation of each coordinate.
    cubic_spline spline_x(t, x);
    cubic_spline spline_y(t, y);

    path.clear();
    azimuths.clear();

    arma::vec tvec = arma::linspace(0, tmax, nsamples);
    auto lonprev = 0.0;
    auto latprev = 0.0;
    for (int i = 0; i < nsamples; ++i) {
        auto xi = spline_x(tvec(i));
        auto yi = spline_y(tvec(i));
        double loni = 0.0;
        double lati = 0.0;
        xy2lonlat(xi, yi, lonref, latref, loni, lati);
        arma::vec2 tmp = arma::vec2{loni, lati};
        path.push_back(std::move(tmp));
        if (i != 0) {
            auto azimuth = iagnt::InstagentUtilities::lonlat_azimuth(lonprev, latprev, loni, lati);
            azimuths.push_back(azimuth);
            if (i == 1) {
                azimuths[0] = azimuth;
            }
        } else {
            lonprev = loni;
            latprev = lati;
            azimuths.push_back(0.0);
        }
    }
    
}

double iagnt::InstagentUtilities::barycentric_interpolation(const arma::vec &x, const arma::vec &y, const double xi)
{
    auto findClosestIndices = [](const arma::vec& x, double xi) {
        arma::vec diff = arma::abs(x - xi); // Compute the absolute difference between xi and each element in x
        int index = diff.index_min(); // Find the index of the minimum value in diff

        // If xi is equal to an element in x, return the indices of the elements that embrace xi
        if (x(index) == xi) {
            if (index == 0) {
                return std::make_pair(index, index + 1);
            } else if (index == x.n_elem - 1) {
                return std::make_pair(index - 1, index);
            } else {
                return std::make_pair(index - 1, index + 1);
            }
        }

        // If xi is less than the minimum element in x, return the first two indices
        if (xi < x.min()) {
            return std::make_pair(0, 1);
        }

        // If xi is greater than the maximum element in x, return the last two indices
        if (xi > x.max()) {
            return std::make_pair(static_cast<int>(x.n_elem - 2), static_cast<int>(x.n_elem - 1));
        }

        // Otherwise, return the indices of the elements that embrace xi
        if (x(index) < xi) {
            return std::make_pair(index, index + 1);
        } else {
            return std::make_pair(index - 1, index);
        }
    };

    auto linearInterpolation = [&findClosestIndices](const arma::vec& x, const arma::vec& y, double xi) {

        auto indices = findClosestIndices(x, xi);
        auto eqvarea = x(indices.second) - x(indices.first); // this might be negative area
        if (fabs(eqvarea) < 1E-20) {
            return y(indices.first);
        }
        double w1 = (x(indices.second) - xi) / eqvarea;
        double w2 = (xi - x(indices.first)) / eqvarea;
        double yi = y(indices.first) * w1 + y(indices.second) * w2;
        return yi;
    };

    return linearInterpolation(x, y, xi);
}

arma::vec iagnt::InstagentUtilities::barycentric_interpolation(const arma::vec &x, const arma::vec &y, const arma::vec &xi)
{
    arma::vec result = xi;
    for (int i = 0, n = xi.n_elem; i < n; ++i) {
        result(i) = barycentric_interpolation(x, y, xi(i));
    }
    return result;
}

void iagnt::InstagentUtilities::agent_attitude_to_fieldmedia_attitude(const double roll,
                                                                      const double pitch,
                                                                      const double azimuth,
                                                                      double &rroll,
                                                                      double &rpitch,
                                                                      double &razimuth)
{
    rroll = -roll;
    /**
     *
     * agent : fieldmedia
     *   -90 : 180
     *     0 : 90
     *    90 : 0
     *
     */
    rpitch = -(pitch + 90);
    razimuth = azimuth;
}

double iagnt::InstagentUtilities::canonical_direction_0_360(double direction)
{
    auto d = direction;
    if (d > 360.0 || d < -360.0) {
        auto nparts = static_cast<int>(floor(d / 360.0));
        d = d - 360.0 * nparts;
    }
    if (d < 0) {
        // e.g. -10deg, converted to 350deg
        d = d + 360.0;
    }
    return d;
}

void iagnt::InstagentUtilities::sampling_on_circle(double clon,
                                                   double clat,
                                                   double radius,
                                                   std::vector<arma::vec2>& samples)
{
    samples.clear();
    const auto ncircum = 32;
    samples.resize(ncircum);
    auto directions = arma::linspace(0, 360, ncircum);
    for (auto ic = 0; ic < ncircum; ++ic) {
        double nlon = 0.0;
        double nlat = 0.0;
        translate_lon_lat(clon, clat, radius, directions(ic), nlon, nlat);
        arma::vec2 tmp = arma::vec2{nlon, nlat};
        samples[ic] = std::move(tmp);
    }
}

void iagnt::InstagentUtilities::sample_2point_bound_points(double p0lon,
                                                           double p0lat,
                                                           double pelon,
                                                           double pelat,
                                                           int ndiameter,
                                                           int nsamples,
                                                           std::vector<arma::vec2> &samples)
{
    // get distance
    auto dist = lonlat_distance(p0lon, p0lat, pelon, pelat);
    if (dist < 1E-20) {
        samples.clear();
        return;
    }

    // get center of the sampling circle
    auto clon = (p0lon + pelon) / 2.0;
    auto clat = (p0lat + pelat) / 2.0;

    // get radius of the sampling circle
    auto radius = ndiameter * dist;

    // get sampling points with nsamples evenly distributed on the circle
    auto sample_on_circle = [&clon, &clat, &radius, &samples](int nsamples) {
        samples.clear();
        samples.reserve(nsamples);
        auto directions = arma::linspace(0, 360, nsamples);
        for (auto ic = 0; ic < nsamples; ++ic) {
            double nlon = 0.0;
            double nlat = 0.0;
            translate_lon_lat(clon, clat, radius, directions(ic), nlon, nlat);
            arma::vec2 tmp = arma::vec2{nlon, nlat};
            samples.emplace_back(std::move(tmp));
        }

        // remove the last point if it is the same as the first point
        if (samples.size() > 1) {
            auto& first = samples.front();
            auto& last = samples.back();
            if (fabs(first(0) - last(0)) < 1E-20 && fabs(first(1) - last(1)) < 1E-20) {
                samples.pop_back();
            }
        }
    };

    // get sampling points
    sample_on_circle(nsamples);

    return;

}

void iagnt::InstagentUtilities::sampling_on_arc(double clon,
                                                double clat,
                                                double radius,
                                                double azimuth1,
                                                double azimuth2,
                                                std::vector<arma::vec2> &samples)
{
    samples.clear();
    auto ncircum = static_cast<int>(fabs(azimuth2 - azimuth1) * SAMPLING_PER_DEGREE);
    if (ncircum < 2) {
        ncircum = 2;
    }
    auto directions = arma::linspace(azimuth1, azimuth2, ncircum);
    samples.reserve(ncircum);
    for (auto ic = 0; ic < ncircum; ++ic) {
        double nlon = 0.0;
        double nlat = 0.0;
        double az = directions(ic);
        if (az < 0) {
            az = az + 360;
        }
        if (az > 360) {
            az = az - 360;
        }
        translate_lon_lat(clon, clat, radius, az, nlon, nlat);
        arma::vec2 tmp = arma::vec2{nlon, nlat};
        samples.emplace_back(std::move(tmp));
    }
}

void iagnt::InstagentUtilities::sampling_on_fan(double clon,
                                                double clat,
                                                double radius,
                                                double azimuth1,
                                                double azimuth2,
                                                std::vector<arma::vec2> &samples)
{
    sampling_on_arc(clon, clat, radius, azimuth1, azimuth2, samples);
    samples.reserve(samples.size()+2);

    arma::vec2 tmp1 = arma::vec2{clon, clat};
    samples.emplace_back(std::move(tmp1));

    arma::vec2 tmp2 = arma::vec2{clon, clat};
    samples.emplace_back(std::move(tmp1));
}

void iagnt::InstagentUtilities::sampling_on_ring_sector(double clon,
                                                        double clat,
                                                        double radius1,
                                                        double radius2,
                                                        double azimuth1,
                                                        double azimuth2,
                                                        std::vector<arma::vec2> &samples)
{
    std::vector<arma::vec2> samples1;
    sampling_on_arc(clon, clat, radius1, azimuth1, azimuth2, samples1);
    std::vector<arma::vec2> samples2;
    sampling_on_arc(clon, clat, radius2, azimuth2, azimuth1, samples2);
    samples.reserve(samples1.size() + samples2.size() + 1);
    arma::vec2 sample0 = samples1.front();

    // move samples1 to samples
    for (auto& sample : samples1) {
        samples.emplace_back(std::move(sample));
    }
    // move samples2 to samples
    for (auto& sample : samples2) {
        samples.emplace_back(std::move(sample));
    }
    samples.emplace_back(std::move(sample0));
}

double iagnt::InstagentUtilities::longitude_scale(double lat)
{
    auto data_limit = [](double d, double v1, double v2){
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


namespace iagnt {
float InstagentUtilities::get_SAMPLING_PER_DEGREE()
{
    return SAMPLING_PER_DEGREE;
}

arma::mat33 InstagentUtilities::rotate_theta(arma::vec3 n, double theta)
{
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
}

arma::vec2 InstagentUtilities::rotate_theta(arma::vec2 v0, double theta)
{
    arma::vec3 n = {0,0,1};
    arma::mat33 rot = rotate_theta(n, theta);
    arma::vec3 vorig = {v0(0), v0(1), 0};
    arma::vec3 vrot = rot * vorig;
    arma::vec2 vres = {vrot(0), vrot(1)};
    return vres;
}

}
