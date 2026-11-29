#ifndef SPHERICALANGLE_H
#define SPHERICALANGLE_H

#include <QObject>
#include "instagent_export_globals.h"
#include <QList>
#include <QPair>
#include <armadillo>
#include "InstagentGlobals.h"

namespace ifldmd {

class INSTAGENT_EXPORT SphericalAngle  : public QObject
{
    Q_OBJECT
public:
    explicit SphericalAngle(QObject* parent);

    /**
     * @brief init_dpitch_and_dazimuth
     * @param dpitch_
     * @param dazimuth_
     * @param epsilon_
     */
    void init_dpitch_and_dazimuth(const double& dpitch,
                                  const double& dazimuth,
                                  const int&  epsilon);

    /**
     * @brief update_pitch_and_azimuth
     * @param pitch, ranges from 0 to 180
     * @param azimuth, ranges from 0 to 360
     */
    void update_pitch_and_azimuth(const double& pitch, const double& azimuth);

    /**
     * @brief project_vertically_scan_horizontally,
     * the projection function that project a revolutionary volume to earth surface
     * this is a simplified horizontal scanning perpendicular project, useful for the agent
     * such agents are typically the vehicles running on plains, fleets criusing
     * on water surfaces
     *
     * @param origin_lon, the projection sphere center longitude, in degree
     * @param origin_lat, the projection sphere center latitude, in degree
     * @param origin_hgt, the projection sphere center height, in meter
     * @param origin_ref, the projection sphere center height reference
     * @param radius, the sphere radius, in meter
     * @param proj_pitch, the spherical angle pitch value (y-axis rotates 0-180), in degree, up - 0deg, down - 180deg
     * @param proj_azimuth, the spherical angle azimuth value (z-axis rotates 0-360), in degree
     * @param polygon, the projected polygon on earth surface, in form of a series of [lon, lat] element list
     * @param condparams, the conditional parameters for calculating the spherical angle volume sampling heights
     */
    void project_vertically_scan_horizontally(const double& origin_lon,
                                              const double& origin_lat,
                                              const double& origin_hgt,
                                              const int origin_ref,
                                              const double& radius,
                                              const double& proj_pitch,
                                              const double& proj_azimuth,
                                              std::vector<arma::vec2> &polygon,
                                              ifldmd::SpherialAngleHorizontalBorderParameters& condparams
                                              );

    /**
     * @brief project_vertically_scan_ring_sector
     * project a ring sector
     *
     * @param origin_lon
     * @param origin_lat
     * @param origin_hgt
     * @param origin_ref
     * @param radius
     * @param radiusex
     * @param polygon
     */
    void project_vertically_scan_ring_sector(const double& origin_lon,
                                             const double& origin_lat,
                                             const double& origin_hgt,
                                             const int origin_ref,
                                             const double& radius,
                                             const double& radiusex,
                                             const double& proj_pitch,
                                             const double& proj_azimuth,
                                             std::vector<arma::vec2> &polygon);

    /**
     * @brief project_vertically_scan_vertically
     * the projection function that project a revolutionary volume to earth surface
     * this is a simplified vertical scanning perpendicular project, useful for the agent
     * such agents are typically the vehicles running on plains, fleets criusing
     * on water surfaces
     *
     * @param origin_lon, the projection sphere center longitude, in degree
     * @param origin_lat, the projection sphere center latitude, in degree
     * @param origin_hgt, the projection sphere center height, in meter
     * @param origin_ref, the projection sphere center height reference
     * @param radius, the sphere radius, in meter
     * @param proj_pitch, the spherical angle pitch value (y-axis rotates 0-180), in degree, up - 0deg, down - 180deg
     * @param proj_azimuth, the spherical angle azimuth value (z-axis rotates 0-360), in degree
     * @param polygon, the projected polygon on earth surface, in form of a series of [lon, lat] element list
     * @param condparams, the conditional parameters for calculating the spherical angle volume sampling heights
     */
    void project_vertically_scan_vertically(const double& origin_lon,
                                              const double& origin_lat,
                                              const double& origin_hgt,
                                              const int origin_ref,
                                              const double& radius,
                                              const double& proj_pitch,
                                              const double& proj_azimuth,
                                              QList<arma::vec2>& polygon,
                                              ifldmd::SpherialAngleVerticalBorderParameters& condparams
                                              );



    void project(const double& agent_lon,
                 const double& agent_lat,
                 const double& agent_hgt,
                 const int&    agent_ref,

                 const double& agent_roll,
                 const double& agent_pitch,
                 const double& agent_yaw,

                 const double& smd_install_offsetx,
                 const double& smd_install_offsety,
                 const double& smd_install_offsetz,
                 const int&    smd_install_option,
                 const double& smd_radius,
                 const double& smd_pitch,
                 const double& smd_azimuth
                 );

    bool is_isodirectional();

private:

    /**
     * @brief _project_one_screen_position
     * project one screen position up to the ground location
     * @param pixelu, u axis position of the screen
     * @param pixelv, v axis position of the screen
     * @return
     */
    /**
     * @brief _project_one_screen_position
     * project one screen position up to the ground location
     * @param roll_angle
     * @param field_angle_u
     * @param field_angle_v
     * @param gimbal_pitch
     * @param gimbal_yaw
     * @param asml
     * @param vLon
     * @param vLat
     * @param pixelu, u axis position of the screen
     * @param pixelv, v axis position of the screen
     * @param scope_projection_limit,
     * @return
     */
    arma::vec2 _project_one_screen_position(const double& roll_angle,
                                            const double& field_angle_u,
                                            const double& field_angle_v,
                                            double gimbal_pitch,
                                            const double& gimbal_yaw,
                                            const double& asml,
                                            double vLon,
                                            double vLat,
                                            const double& pixelu,
                                            const double& pixelv,
                                            const double& scope_projection_limit);

    QList<arma::vec2> _build_screen_polygon();

private:

    void _correct_dpitch_and_dazimuth();
    static void _correct_pitch_and_azimuth(double &pitch, double &azimuth);

private:

    struct Point {
        double x;
        double y;
        double z;
    };

#define M_PI 3.141592653589793238462

    /**
     * @brief get_intersection
     * @param xc, sphere center x
     * @param yc, sphere center y
     * @param zc, sphere center z
     * @param r
     * @param az
     * @param pch
     *
     * pitch ranges [0, 180), azimuth = 0
     * pch = 0, coherent to z+
     * pch = 90, coherent to x+
     * pch = 180-, coherent to z-
     *                 ^ z
     *                 |
     *                 |     y
     *                 |    /
     *                 |-------pitch (0-180)
     *                 |  /   |
     *                 | /    |
     *                 |/     |
     * ----------------o----------------->x
     *                /|      |
     *               / |      |
     *              /  |      |
     *             /   |-------
     *            /    |
     *                 |
     *
     * azimuth ranges [0, 360), pitch = 90
     * az = 0, coherent to x+
     * az = 90, coherent to y+
     * az = 180, coherent to x-
     * az = 270, coherent to y-
     * az = 360-, coherent to x+
     *                 ^ z
     *                 |
     *                 |     y
     *                 |    /
     *              ------90-------
     *             /   |  /      /
     *            /    | /      /
     *           /     |/      /
     * --------180------o-----0----------->x
     *         /      /|     /
     *        /      / |    /
     *       /      /  |   /
     *      ------270------
     *            /    |
     *                 |
     *
     *
     * @return intersection point coordinates
     */
    Point get_intersection(const double& xc, const double& yc, const double& zc,
                           const double& r,
                           double az, double pch);

private:

    double dpitch_    = 0.0;  // spherial angle pitch angle difference
    double dazimuth_  = 0.0;  // spherial angle azimuth angle difference
    int  epsilon_     = 0.0;  // variant variable, reserved

};


}



#endif // SPHERICALANGLE_H
