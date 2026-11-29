#include "SphericalAngle.h"
#include "InstagentUtilities.h"
#include "DemCalculator.h"

ifldmd::SphericalAngle::SphericalAngle(QObject* parent)
    : QObject(nullptr)
{

}

void ifldmd::SphericalAngle::init_dpitch_and_dazimuth(const double& dpitch,
                                                      const double& dazimuth,
                                                      const int&  epsilon)
{
    dpitch_ = dpitch;
    dazimuth_ = dazimuth;
    epsilon_ = epsilon;
    _correct_dpitch_and_dazimuth();
}

void ifldmd::SphericalAngle::update_pitch_and_azimuth(const double &pitch, const double &azimuth)
{
    this->dpitch_ = fabs(pitch);
    this->dazimuth_ = fabs(azimuth);
    _correct_dpitch_and_dazimuth();
}

void ifldmd::SphericalAngle::project_vertically_scan_horizontally(const double& origin_lon,
                                                                 const double& origin_lat,
                                                                 const double& origin_hgt,
                                                                 const int origin_ref,
                                                                 const double& radius,
                                                                 const double& pitch,
                                                                 const double& azimuth,
                                                                 std::vector<arma::vec2> &polygon,
                                                                 ifldmd::SpherialAngleHorizontalBorderParameters &condparams)
{
    // clear up the polygon
    polygon.clear();

    // prepare sampling functions
    auto sampling_on_circle = [=, &polygon](double radius){
        iagnt::InstagentUtilities::sampling_on_circle(origin_lon, origin_lat, radius, polygon);
    };

    auto sampling_on_fan = [=, &polygon](double radius, double az1, double az2){
        iagnt::InstagentUtilities::sampling_on_fan(origin_lon, origin_lat, radius, az1, az2, polygon);
    };

    SphAngleConsts c;
    _correct_dpitch_and_dazimuth();

    // process azimuths
    auto is_isodirectional = this->is_isodirectional();
    auto semi_dazimuth = this->dazimuth_ * 0.5;
    if (fabs(semi_dazimuth) < c.min_semi_azimuth) {
        semi_dazimuth = c.min_semi_azimuth;
    }
    auto azimuth_start = azimuth - semi_dazimuth;  // could be less than 0, OK!
    auto azimuth_end   = azimuth + semi_dazimuth;  // could be greater than 360, OK!

    // process pitches
    auto semi_dpitch = this->dpitch_ * 0.5;
    if (fabs(semi_dpitch) < c.min_semi_pitch) {
        semi_dpitch = c.min_semi_pitch;
    }
    auto pitch_top = pitch - semi_dpitch;
    pitch_top = pitch_top < 0 ? 0 : pitch_top;

    auto pitch_bottom = pitch + semi_dpitch;
    pitch_bottom = pitch_bottom > 180 ? c.max_pitch : pitch_bottom;

    auto pitch_top_range = pitch_top < 90 ? PitchTopRange_LT_90 : PitchTopRange_GE_90;
    auto pitch_bottom_range = pitch_bottom < 90 ? PitchBottomRange_LT_90 : PitchBottomRange_GE_90;
    auto pitch_range_overall_condition = pitch_top_range + pitch_bottom_range;

    condparams.overall_condition = static_cast<PitchTopBottomHorizontalRangeOverallCondition>(pitch_range_overall_condition);

    switch (pitch_range_overall_condition) {
    case PitchTopBottomAllRanges_LT_90: // all less than 90
    {
        /**
         *                 0 pitch
         *  |                   ^ z
         *  |                   |__pt__pitch_top
         *  |                   |     /
         *  |                   |---pr----.pitch_bottom
         *  |                   |   /   .
         *  |                   |  /  .
         *  |                   | / .
         *  |                 /]|/.                                  \
         *  |   -------------[ ]o----------------->x  90 pitch   \____\___ vehicle direction
         *  |                 \]|                                     /
         *  |                   |                                    /
         *  |                   |
         *  |                   |
         *  |                   |
         *  |                   | 180 pitch
         *  V
         *  projection direction (vertical)
         *
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < pr
         *  pt = r * sin(pitch_top)
         *
         *         +-+ u * tan(90 - pitch_top)  when 0<u<pt
         *  htop = |
         *         +-+ sqrt(r*r - u*u)          when pt<u<pr
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < pr
         *
         *  hbottom = u * tan(90 - pitch_bottom)
         *
         *  hbottom = hbottom + origin_hgt
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        // projected radius
        const auto pr = radius * sin(pitch_bottom / 180.0 * M_PI);
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(pr);
        } else {
            sampling_on_fan(pr, azimuth_start, azimuth_end);
        }

        // pitch top plane normal vector
        condparams.pitch_top_normal = {-cos(pitch_top / 180.0 * M_PI), 0, sin(pitch_bottom / 180.0 * M_PI)};
        // pitch bottom plane normal vector
        condparams.pitch_bottom_normal = {-cos(pitch_bottom / 180.0 * M_PI), 0, sin(pitch_bottom / 180.0 * M_PI)};
        condparams.radius = radius;

        break;
    }
    case PitchTopBottomRanges_OVER_90: // ranges over 90
    {
        /**
         *                 0 pitch
         *   |                   ^ z
         *   |                   |     pitch_top
         *   |                   |     / .
         *   |                   |    /    .
         *   |                   |   /      .
         *   |                   |  /        .
         *   |                   | /          .
         *   |                 /]|/           .                       \
         *   |   -------------[ ]o-----pr-----+---->x  90 pitch   \____\___ vehicle direction
         *   |                 \]| .          .                        /
         *   |                   |   .       .                        /
         *   |                   |     .    .
         *   |                   |       . .
         *   |                   |        .pitch_bottom
         *   |                   |
         *   |                   | 180 pitch
         *   V
         *   projection direction (vertical)
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < r
         *  pt = r * sin(pitch_top)
         *
         *         +-+ u * tan(90 - pitch_top)  when 0<u<pt
         *  htop = |
         *         +-+ sqrt(r*r - u*u)          when pt<u<r
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < r
         *  pt = r * sin(pitch_bottom - 90);
         *
         *            +-+ (-u) * tan(pitch_bottom - 90)  when 0<u<pt
         *  hbottom = |
         *            +-+ (-1)*sqrt(r*r - u*u)           when pt<u<r
         *
         *  hbottom = hbottom + origin_hgt
         *
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(radius);
        } else {
            sampling_on_fan(radius, azimuth_start, azimuth_end);
        }

        // pitch top plane normal vector
        condparams.pitch_top_normal = {-cos(pitch_top / 180.0 * M_PI), 0, sin(pitch_bottom / 180.0 * M_PI)};
        // pitch bottom plane normal vector
        condparams.pitch_bottom_normal = {cos((180.0 - pitch_bottom) / 180.0 * M_PI), 0, sin((180.0 - pitch_bottom) / 180.0 * M_PI)};
        condparams.radius = radius;

        break;
    }
    case PitchTopBottomAllRanges_GT_90: // all greater than 90
    {
        /**
         *                      0 pitch
         *                      ^ z
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                /]|                                     \
         *   |  -------------[ ]o----------------->x  90 pitch    \____\___ vehicle direction
         *   |                \]|. .                                   /
         *   |                  | .   .                               /
         *   |                  |  .     .
         *   |                  |------pr----. pitch_top
         *   |                  |      .
         *   |                  |        .pitch_bottom
         *   |                  |----pt----
         *   |                  | 180 pitch
         *   V
         *   projection direction (vertical)
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < pr
         *
         *  htop = (-u) * tan(pitch_top - 90)
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < pr
         *  pt = r * cos(pitch_bottom - 90)
         *
         *            +-+ (-u) * tan(pitch_bottom - 90)  when 0<u<pt
         *  hbottom = |
         *            +-+ (-1)*sqrt(r*r - u*u)           when pt<u<pr
         *
         *  hbottom = hbottom + origin_hgt
         *
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        const auto pr = radius * cos ((pitch_top - 90.0) / 180.0 * M_PI);
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(pr);
        } else {
            sampling_on_fan(pr, azimuth_start, azimuth_end);
        }

        // pitch top plane normal vector
        condparams.pitch_bottom_normal = {cos((180.0 - pitch_top) / 180.0 * M_PI), 0, sin((180.0 - pitch_top) / 180.0 * M_PI)};
        // pitch bottom plane normal vector
        condparams.pitch_bottom_normal = {cos((180.0 - pitch_bottom) / 180.0 * M_PI), 0, sin((180.0 - pitch_bottom) / 180.0 * M_PI)};
        condparams.radius = radius;

        break;
    }
    default:
        sampling_on_circle(radius);
        break;
    }

}

void ifldmd::SphericalAngle::project_vertically_scan_ring_sector(const double& origin_lon,
                                                                 const double& origin_lat,
                                                                 const double& origin_hgt,
                                                                 const int origin_ref,
                                                                 const double& inner_radius,
                                                                 const double& outer_radius,
                                                                 const double& pitch,
                                                                 const double& azimuth,
                                                                 std::vector<arma::vec2> &polygon)
{
    // clear up the polygon
    polygon.clear();

    // prepare sampling functions
    auto sampling_on_circle = [=, &polygon](double radius){
        iagnt::InstagentUtilities::sampling_on_circle(origin_lon, origin_lat, radius, polygon);
    };

    auto sampling_on_fan = [=, &polygon](double inner_radius, double outer_radius, double az1, double az2){
        //        iagnt::InstagentUtilities::sampling_on_fan(origin_lon, origin_lat, radius, az1, az2, polygon);
        iagnt::InstagentUtilities::sampling_on_ring_sector(origin_lon,
                                                           origin_lat,
                                                           inner_radius,
                                                           outer_radius,
                                                           az1,
                                                           az2, polygon);
    };

    SphAngleConsts c;
    _correct_dpitch_and_dazimuth();

    // process azimuths
    auto is_isodirectional = this->is_isodirectional();
    auto semi_dazimuth = this->dazimuth_ * 0.5;
    if (fabs(semi_dazimuth) < c.min_semi_azimuth) {
        semi_dazimuth = c.min_semi_azimuth;
    }
    auto azimuth_start = azimuth - semi_dazimuth;  // could be less than 0, OK!
    auto azimuth_end   = azimuth + semi_dazimuth;  // could be greater than 360, OK!

    // process pitches
    auto semi_dpitch = this->dpitch_ * 0.5;
    if (fabs(semi_dpitch) < c.min_semi_pitch) {
        semi_dpitch = c.min_semi_pitch;
    }
    auto pitch_top = pitch - semi_dpitch;
    pitch_top = pitch_top < 0 ? 0 : pitch_top;

    auto pitch_bottom = pitch + semi_dpitch;
    pitch_bottom = pitch_bottom > 180 ? c.max_pitch : pitch_bottom;

    auto pitch_top_range = pitch_top < 90 ? PitchTopRange_LT_90 : PitchTopRange_GE_90;
    auto pitch_bottom_range = pitch_bottom < 90 ? PitchBottomRange_LT_90 : PitchBottomRange_GE_90;
    auto pitch_range_overall_condition = pitch_top_range + pitch_bottom_range;

    switch (pitch_range_overall_condition) {
    case PitchTopBottomAllRanges_LT_90: // all less than 90
    {
        /**
         *                 0 pitch
         *  |                   ^ z
         *  |                   |__pt__pitch_top
         *  |                   |     /
         *  |                   |---pr----.pitch_bottom
         *  |                   |   /   .
         *  |                   |  /  .
         *  |                   | / .
         *  |                 /]|/.                                  \
         *  |   -------------[ ]o----------------->x  90 pitch   \____\___ vehicle direction
         *  |                 \]|                                     /
         *  |                   |                                    /
         *  |                   |
         *  |                   |
         *  |                   |
         *  |                   | 180 pitch
         *  V
         *  projection direction (vertical)
         *
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < pr
         *  pt = r * sin(pitch_top)
         *
         *         +-+ u * tan(90 - pitch_top)  when 0<u<pt
         *  htop = |
         *         +-+ sqrt(r*r - u*u)          when pt<u<pr
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < pr
         *
         *  hbottom = u * tan(90 - pitch_bottom)
         *
         *  hbottom = hbottom + origin_hgt
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        // projected radius
        const auto pro = outer_radius * sin(pitch_bottom / 180.0 * M_PI);
        const auto pri = inner_radius * sin(pitch_bottom / 180.01 * M_PI);
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(pro);
        } else {
            sampling_on_fan(pri, pro, azimuth_start, azimuth_end);
        }


        break;
    }
    case PitchTopBottomRanges_OVER_90: // ranges over 90
    {
        /**
         *                 0 pitch
         *   |                   ^ z
         *   |                   |     pitch_top
         *   |                   |     / .
         *   |                   |    /    .
         *   |                   |   /      .
         *   |                   |  /        .
         *   |                   | /          .
         *   |                 /]|/           .                       \
         *   |   -------------[ ]o-----pr-----+---->x  90 pitch   \____\___ vehicle direction
         *   |                 \]| .          .                        /
         *   |                   |   .       .                        /
         *   |                   |     .    .
         *   |                   |       . .
         *   |                   |        .pitch_bottom
         *   |                   |
         *   |                   | 180 pitch
         *   V
         *   projection direction (vertical)
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < r
         *  pt = r * sin(pitch_top)
         *
         *         +-+ u * tan(90 - pitch_top)  when 0<u<pt
         *  htop = |
         *         +-+ sqrt(r*r - u*u)          when pt<u<r
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < r
         *  pt = r * sin(pitch_bottom - 90);
         *
         *            +-+ (-u) * tan(pitch_bottom - 90)  when 0<u<pt
         *  hbottom = |
         *            +-+ (-1)*sqrt(r*r - u*u)           when pt<u<r
         *
         *  hbottom = hbottom + origin_hgt
         *
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(outer_radius);
        } else {
            sampling_on_fan(inner_radius, outer_radius, azimuth_start, azimuth_end);
        }


        break;
    }
    case PitchTopBottomAllRanges_GT_90: // all greater than 90
    {
        /**
         *                      0 pitch
         *                      ^ z
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                  |
         *   |                /]|                                     \
         *   |  -------------[ ]o----------------->x  90 pitch    \____\___ vehicle direction
         *   |                \]|. .                                   /
         *   |                  | .   .                               /
         *   |                  |  .     .
         *   |                  |------pr----. pitch_top
         *   |                  |      .
         *   |                  |        .pitch_bottom
         *   |                  |----pt----
         *   |                  | 180 pitch
         *   V
         *   projection direction (vertical)
         *
         *   /]
         *  [ ] means the sensing media transmitter
         *   \]
         *
         *  for TOP line u along x
         *  0 < u < pr
         *
         *  htop = (-u) * tan(pitch_top - 90)
         *
         *  htop = htop + origin_hgt
         *
         *  for BOTTOM line u along x
         *  0 < u < pr
         *  pt = r * cos(pitch_bottom - 90)
         *
         *            +-+ (-u) * tan(pitch_bottom - 90)  when 0<u<pt
         *  hbottom = |
         *            +-+ (-1)*sqrt(r*r - u*u)           when pt<u<pr
         *
         *  hbottom = hbottom + origin_hgt
         *
         *
         *  PARAMETERS:
         *  pitch_range_overall_condition, pitch_top, pitch_bottom, r
         *
         */
        const auto pro = outer_radius * cos ((pitch_top - 90.0) / 180.0 * M_PI);
        const auto pri = inner_radius * cos ((pitch_top - 90.0) / 180.0 * M_PI);
        if (is_isodirectional) {
            // isodirectional project, i.e. a circle in 2D, a revolutionary body in 3D
            // just considering the pitch angle difference
            sampling_on_circle(pro);
        } else {
            sampling_on_fan(pri, pro, azimuth_start, azimuth_end);
        }


        break;
    }
    default:
        sampling_on_circle(outer_radius);
        break;
    }
}

void ifldmd::SphericalAngle::project_vertically_scan_vertically(const double& origin_lon,
                                                                 const double& origin_lat,
                                                                 const double& origin_hgt,
                                                                 const int origin_ref,
                                                                 const double& radius,
                                                                 const double& proj_pitch,
                                                                 const double& proj_azimuth,
                                                                 QList<arma::vec2> &polygon,
                                                                 SpherialAngleVerticalBorderParameters &condparams)
{
    polygon.clear();

    SphAngleConsts c;
    _correct_dpitch_and_dazimuth();

    // 获得海拔高度
    auto asml = DemCalculator::get_canonical_height(origin_lon,
                                                    origin_lat,
                                                    origin_hgt,
                                                    origin_ref,
                                                    0);

    auto relative_hgt = asml - DemCalculator::get_elevation(origin_lon, origin_lat);

    auto compute_scope_pitch_limit_by_relative_hgt = [](const double& x){
        // using https://mycurvefit.com/ to make the function fitting
        //        const arma::vec rhgts = {0.0, 300.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0, 10000.0, 50000.0};
        //        const arma::vec almts = {5.0, 20.0,  25.0,  45.0,   55.0,   58.0,   62.0,   67.0,    82.0   };
        return 80.98792 + (3.927308 - 80.98792)/(1.0 + std::pow((x/1147.693), 0.8984078));
    };

    const double& scope_pitch_limit = compute_scope_pitch_limit_by_relative_hgt(relative_hgt);

    auto convert_projection_pitch_to_gimbal_pitch = [](const double& projection_pitch){


        /**
         *             PROJECTION PITCH        ---convert to--->     GIMBAL PITCH (AIRCRAFT PITCH)
         *                    0 pitch                                           90 pitch
         *                    ^ z                                               ^ z
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *    ----------------o----------------->x  90 pitch    ----------------o----------------->x  0 pitch
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
         *                    |                                                 |
          *                  180 pitch                                         -90 pitch
         */


        return 180.0 - projection_pitch - 90.0;
    };

    // 将投影俯仰角转换为吊舱俯仰角
    const auto gimbal_pitch = convert_projection_pitch_to_gimbal_pitch(proj_pitch);

    // 给定视口的角点坐标可以计算出向地面投影的点经纬度位置
    auto build_projection_point = [this,
                                &gimbal_pitch,
                                &proj_azimuth,
                                &asml,
                                &origin_lon,
                                &origin_lat,
                                &scope_pitch_limit](double u, double v) -> arma::vec2 {
        return _project_one_screen_position(0.0,
                                            this->dpitch_,
                                            this->dazimuth_,
                                            gimbal_pitch,
                                            proj_azimuth,
                                            asml,
                                            origin_lon,
                                            origin_lat,
                                            u,
                                            v,
                                            scope_pitch_limit);
    };

    /**
     *
     * 视口坐标系
     * (0.0, 0.0)       (1.0, 0.0)
     *      +----------------+    ——
     *      |                |     ^
     *      |                |     |
     *      |                |   dpitch
     *      |                |     |
     *      |                |     V
     *      +----------------+    --
     * (0.0, 1.0)       (1.0, 1.0)
     *      |<------+------->|
     *              |
     *              +----- dazimuth
     *
     */
    arma::vec2 pp_00_00 = build_projection_point(0.0, 0.0); //左上角
    arma::vec2 pp_00_10 = build_projection_point(0.0, 1.0); //左下角
    arma::vec2 pp_10_10 = build_projection_point(1.0, 1.0); //右下角
    arma::vec2 pp_10_00 = build_projection_point(1.0, 0.0); //右上角

    polygon.append(pp_00_00);
    polygon.append(pp_00_10);
    polygon.append(pp_10_10);
    polygon.append(pp_10_00);
    polygon.append(pp_00_00);

//    switch (pitch_range_overall_condition) {
//    case PitchTopBottomAllRanges_LT_90: // all less than 90
//    {
//        /**
//         *                     0 pitch                           projected to y-z plane
//         *                     ^ z                                      ^z
//         *                     |__pt__pitch_top......................+--|--+
//         *                     |     /                              /   |   \
//         *  vehicle direction  |---pr----.pitch_bottom.............+    |    +
//         *                     |   /   .                            \   |   /
//         *           ^         |  /  .                               \  |  /
//         *           |         | / .                                  \ | /
//         *           |       /]|/.                                     \|/
//         *     ---  /|\ ----[ ]o----------------->x  90 pitch           O---------->y
//         *         / | \     \]|                                        |  ^ az 90 degree
//         *          /          |                                        |  |
//         *                     |                                        |--+
//         *                     |                                        X 0 az degree
//         *                     |
//         *                     | 180 pitch
//         *
//         *  ----------------------------------> projection direction (horizontal)
//         *
//         *
//         *   /]
//         *  [ ] means the sensing media transmitter
//         *   \]
//         */
//        const auto pt = radius * sin(pitch_top / 180.01 * M_PI);
//        const auto pr = radius * sin(pitch_bottom / 180.0 * M_PI);

//        const auto ypt_start = pt * sin(azimuth_start / 180.01 * M_PI);
//        const auto ypt_end   = pt * sin(azimuth_end   / 180.01 * M_PI);

//        const auto ypr_start = pr * sin(azimuth_start / 180.01 * M_PI);
//        const auto ypr_end   = pr * sin(azimuth_end   / 180.01 * M_PI);

//        const auto zpt_start = radius * cos(pitch_top / 180.01 * M_PI);
//        const auto zpt_end   = zpt_start;

//        const auto zpr_start = radius * cos(pitch_bottom / 180.01 * M_PI);
//        const auto zpr_end   = zpr_start;

//        // ordered to form a polygon
//        // pt_start, pr_start, origin, pr_end, pt_end
//        // force y-z to be lon/lat convertible


//        break;

//    }
//    case PitchTopBottomRanges_OVER_90: {
//        /**
//         *                     0 pitch                           projected to y-z plane
//         *                     ^ z                                      ^z
//         *                     |     pitch_top................       +--|--+
//         *                     |     / .                          .     |     .
//         *  vehicle direction  |    /    .                       .      |      .
//         *                     |   /      .                     .       |       .
//         *           ^         |  /        .                   .        |        .
//         *           |         | /          .                  .        |        .
//         *           |       /]|/           .                  .        |        .
//         *     ---  /|\ ----[ ]o-----pr-----+---->x  90 pitch  |        O--------|--->y
//         *         / | \     \]| .          .                  .        |        .
//         *          /          |   .       .                   .        |        .
//         *                     |     .    .                     .       |      .
//         *                     |       . .                        .     |    .
//         *                     |        .pitch_bottom                +--|--+
//         *                     | 180 pitch
//         *
//         *  ----------------------------------> projection direction (horizontal)
//         *
//         *
//         *   /]
//         *  [ ] means the sensing media transmitter
//         *   \]
//         */
//        const auto pt = radius * sin(pitch_top / 180.01 * M_PI);
//        const auto pb = radius * sin((pitch_bottom - 90) / 180.01 * M_PI);

//        break;
//    }
//    case PitchTopBottomAllRanges_GT_90: {
//        /**
//         *                     0 pitch                           projected to y-z plane
//         *                     ^ z                                      ^z
//         *                     |                                        |
//         *                     |                                        |
//         *  vehicle direction  |                                        |
//         *                     |                                        |
//         *           ^         |                                        |
//         *           |         |                                        |
//         *           |       /]|                                        |
//         *     ---  /|\ ----[ ]o-----pr-----+---->x  90 pitch           O------------>y
//         *         / | \     \]|. .                                  /  |  \
//         *          /          | .   .                              /   |   \
//         *                     |  .     .                          /    |    \
//         *                     |------pr----. pitch_top           +     |     +
//         *                     |      .                            \    |    /
//         *                     |        .pitch_bottom               \   |   /
//         *                     |----pt----                           +--|--+
//         *                     | 180 pitch
//         *
//         *  ----------------------------------> projection direction (horizontal)
//         *
//         *
//         *   /]
//         *  [ ] means the sensing media transmitter
//         *   \]
//         */


//        const auto pt = radius * cos ((pitch_top - 90.0) / 180.0 * M_PI);
//        const auto pb = radius * cos ((pitch_bottom - 90.0) / 180.0 * M_PI);


//        break;
//    }
//    }
}


void ifldmd::SphericalAngle::project(const double& agent_lon,
                                    const double& agent_lat,
                                    const double& agent_hgt,
                                    const int &agent_ref,

                                    const double& agent_roll,
                                    const double& agent_pitch,
                                    const double& agent_yaw,

                                    const double& smd_install_offsetx,
                                    const double& smd_install_offsety,
                                    const double& smd_install_offsetz,
                                    const int &smd_install_option,

                                    const double& smd_radius,
                                    const double& smd_pitch,
                                    const double& smd_azimuth)
{

}

bool ifldmd::SphericalAngle::is_isodirectional()
{
    // process azimuths
    return fabs(this->dazimuth_ - 360) < 1E-3;
}

arma::vec2 ifldmd::SphericalAngle::_project_one_screen_position(const double& roll_angle,
                                                                const double& field_angle_u,
                                                                const double& field_angle_v,
                                                                double gimbal_pitch,
                                                                const double& gimbal_yaw,
                                                                const double& altasl,
                                                                double vLon,
                                                                double vLat,
                                                                const double& pixel_u,
                                                                const double& pixel_v,
                                                                const double& scope_projection_limit)
{
    auto from_euler = [](double roll, double pitch, double yaw) -> arma::mat33 {
        double cp = cos(pitch);
        double sp = sin(pitch);
        double sr = sin(roll);
        double cr = cos(roll);
        double sy = sin(yaw);
        double cy = cos(yaw);

        arma::vec3 a;
        a(0) = cp * cy;
        a(1) = (sr * sp * cy) - (cr * sy);
        a(2) = (cr * sp * cy) + (sr * sy);
        arma::vec3 b;
        b(0) = cp * sy;
        b(1) = (sr * sp * sy) + (cr * cy);
        b(2) = (cr * sp * sy) - (sr * cy);
        arma::vec3 c;
        c(0) = -sp;
        c(1) = sr * cp;
        c(2) = cr * cp;
        arma::mat33 result;
        result.col(0) = a;
        result.col(1) = b;
        result.col(2) = c;
        return result;
    };

    auto DCM = [](arma::mat33 m) -> arma::vec3 {
        return arma::vec3({m(0,0), m(0,1), m(0,2)});
    };

    auto ter_alt = DemCalculator::get_elevation(vLon, vLat);

    if(gimbal_pitch > -scope_projection_limit)
    {
        gimbal_pitch = -scope_projection_limit;
    }


    //    if(fieldAngle < aosk_sensingmedia_screen_projection_limit_param)
    //    {
    //        fieldAngle = aosk_sensingmedia_screen_projection_limit_param;
    //    }
    int R_on = 0;
    {
        double x, y, z;
        double sigma_um = field_angle_u * arma::datum::pi / 180.0;//水平视场角
        double sigma_vm = field_angle_v * arma::datum::pi / 180.0;//垂直视场角 (sigma_um / 1920.0) * 1080.0;
        double phiPitch = gimbal_pitch * arma::datum::pi / 180.0;

        double sigma_u = atan((2 * pixel_u - 1) * tan(sigma_um * 0.5) / 1);
        double sigma_v = -atan((2 * pixel_v - 1) * tan(sigma_vm * 0.5) / 1);
        arma::vec3 Pu = DCM(from_euler(roll_angle * arma::datum::pi / 180.0, phiPitch, gimbal_yaw * arma::datum::pi / 180.0));
        double H = altasl - ter_alt;//飞机的海拔高度-地形的海拔高度
        if(H < 20){
            H = 0;
        }else{
            H = H - 20;
        }
        double R = 35.0; //激光测距值
        double Hr = 0.0;
        arma::vec3 Pc;

        if (R_on != 1) {
            R = static_cast<int>(abs(H / Pu(2)));
        }
        Pc = Pu * R;
        if (R_on != 1)
            Hr = H;
        else
            Hr = abs(Pc(2));
        double P12 = sqrt(pow(Pc(0), 2) + pow(Pc(1), 2));
        double phi_s = roll_angle * arma::datum::pi / 180.0;
        double c_phi_s = cos(phi_s);
        double s_phi_s = sin(phi_s);
        double Pc_s1 = c_phi_s * Pc(0) - s_phi_s * Pc(1);
        double Pc_s2 = s_phi_s * Pc(0) + c_phi_s * Pc(1);
        double varphi = abs(arma::datum::pi * 0.5 + phiPitch);// Math.Acos(Hr / R);//算角度

        double e6 = 0.000001;//1e-6
        double sigma_v1 = varphi + sigma_v;
        if (sigma_v1 >= (arma::datum::pi / 2 - e6))
            sigma_v1 = (arma::datum::pi / 2 - e6);
        double dv = Hr * tan(sigma_v1) - P12;
        double du = Hr / cos(sigma_v1) * tan(sigma_u);
        if (P12 > e6)
        {
            x = (dv * Pc_s1 - du * Pc_s2) / P12 + Pc(0);
            y = (dv * Pc_s2 + du * Pc_s1) / P12 + Pc(1);
        }
        else
        {
            x = dv * c_phi_s + du * s_phi_s;
            y = dv * s_phi_s - du * c_phi_s;
        }

        z = Hr;
        //        if (x != 0 || y != 0)
        if (abs(x-0.0) > e6 || abs(y-0.0) > e6)
        {
            double dLat = x * 89.83204953368922f * 1e-7f;
            double dLng = (y * 89.83204953368922f * 1e-7f) / cos(vLat / 57.3);
            vLat += dLat;
            vLon += dLng;
        }
    }
    return arma::vec2({vLon, vLat});
}

void ifldmd::SphericalAngle::_correct_dpitch_and_dazimuth()
{
    _correct_pitch_and_azimuth(this->dpitch_, this->dazimuth_);
}

void ifldmd::SphericalAngle::_correct_pitch_and_azimuth(double &pitch, double &azimuth)
{
    if (azimuth < 0 || azimuth > 360) {
        azimuth = 0;
    }
    if (pitch < 0 || pitch > 180) {
        pitch = 0;
    }
}

ifldmd::SphericalAngle::Point ifldmd::SphericalAngle::get_intersection(const double& x,
                                                                     const double& y,
                                                                     const double& z,
                                                                     const double& r,
                                                                     double az,
                                                                     double pch)
{


    if (az < 0 || az > 360) {
        throw "Invalid azimuth";
    }

    az = az * M_PI / 180;

    if (pch < 0 || pch > 360) {
        throw "Invalid pitch";
    }

    pch = pch * M_PI / 180;
    pch = pch >= M_PI ? 2 * M_PI - pch : pch;

    az = fmod(az, 2*M_PI);
    pch = fmod(pch, M_PI);

    double dx = sin(pch) * cos(az);
    double dy = sin(pch) * sin(az);
    double dz = cos(pch);

    double cx = 0 - x;
    double cy = 0 - y;
    double cz = 0 - z;

    double a = dx*dx + dy*dy + dz*dz;
    double b = 2*(cx*dx + cy*dy + cz*dz);
    double c = cx*cx + cy*cy + cz*cz - r*r;

    double d = b*b - 4*a*c;

    if (d < 0) {
        Point p;
        p.x = NAN;
        p.y = NAN;
        p.z = NAN;
        return p;
    }

    double t1 = (-b + sqrt(d)) / (2*a);
    Point p;
    p.x = x + t1*dx;
    p.y = y + t1*dy;
    p.z = z + t1*dz;

    return p;
}
