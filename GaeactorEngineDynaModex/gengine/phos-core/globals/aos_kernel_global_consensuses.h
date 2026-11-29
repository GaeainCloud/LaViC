#ifndef AOS_KERNEL_GLOBAL_CONSENSUSES_H
#define AOS_KERNEL_GLOBAL_CONSENSUSES_H

#include <QString>

namespace aos {


// general consensuses
DECLARE_CONSTANT_QSTRING(cnsnss_acceleration_distance                  , "cnsnss_acceleration_distance")
DECLARE_CONSTANT_QSTRING(cnsnss_deceleration_distance                  , "cnsnss_deceleration_distance")
DECLARE_CONSTANT_QSTRING(cnsnss_general_ceilling_height                , "cnsnss_general_ceilling_height")
DECLARE_CONSTANT_QSTRING(cnsnss_altitude_above_mean_sea_level          , "cnsnss_altitude_above_mean_sea_level")
DECLARE_CONSTANT_QSTRING(cnsnss_max_climbing_rate                      , "cnsnss_max_climbing_rate")
DECLARE_CONSTANT_QSTRING(cnsnss_max_falling_rate                       , "cnsnss_max_falling_rate")
DECLARE_CONSTANT_QSTRING(cnsnss_max_air_speed                          , "cnsnss_max_air_speed")
DECLARE_CONSTANT_QSTRING(cnsnss_min_air_speed                          , "cnsnss_min_air_speed")
DECLARE_CONSTANT_QSTRING(cnsnss_default_air_speed                      , "cnsnss_default_air_speed")
DECLARE_CONSTANT_QSTRING(cnsnss_min_turning_radius                     , "cnsnss_min_turning_radius")
DECLARE_CONSTANT_QSTRING(cnsnss_default_turning_radius                 , "cnsnss_default_turning_radius")
DECLARE_CONSTANT_QSTRING(cnsnss_turning_clockwise                      , "cnsnss_turning_clockwise")
DECLARE_CONSTANT_QSTRING(cnsnss_max_overload_g                         , "cnsnss_max_overload_g")
DECLARE_CONSTANT_QSTRING(cnsnss_is_pos_data_downloadable               , "cnsnss_is_pos_data_downloadable")
DECLARE_CONSTANT_QSTRING(cnsnss_is_pos_data_sftp                       , "cnsnss_is_pos_data_sftp")
DECLARE_CONSTANT_QSTRING(cnsnss_snapshot_distance_interval             , "cnsnss_snapshot_distance_interval")
DECLARE_CONSTANT_QSTRING(cnsnss_course_spacing                         , "cnsnss_course_spacing")
DECLARE_CONSTANT_QSTRING(cnsnss_field_height                           , "cnsnss_field_height")

//const double cnsnss_airspeed_epsilon                        = 0.001;
//const double cnsnss_radius_epsilon                          = 0.001;
const double cnsnss_default_epsilon                          = 0.001;

DECLARE_CONSTANT_QSTRING(cnsnss_return2home_voltage_min                , "cnsnss_return2home_voltage_min")
DECLARE_CONSTANT_QSTRING(cnsnss_return2home_voltage_dft                , "cnsnss_return2home_voltage_dft")
DECLARE_CONSTANT_QSTRING(cnsnss_return2home_voltage_max                , "cnsnss_return2home_voltage_max")


// POD reldated consensuses
DECLARE_CONSTANT_QSTRING(cnsnss_pod_pip_status                         , "cnsnss_pod_pip_status")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_guide_mode                         , "cnsnss_pod_guide_mode")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_switch_on_recording                , "cnsnss_pod_switch_on_recording")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_switch_off_recording               , "cnsnss_pod_switch_off_recording")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_video_source_url                   , "cnsnss_pod_video_source_url")


DECLARE_CONSTANT_QSTRING(cnsnss_pod_target_longitude                   , "cnsnss_pod_target_longitude")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_target_latitude                    , "cnsnss_pod_target_latitude")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_target_altitude                    , "cnsnss_pod_target_altitude")

DECLARE_CONSTANT_QSTRING(cnsnss_pod_position_longitude                 , "cnsnss_pod_position_longitude")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_position_latitude                  , "cnsnss_pod_position_latitude")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_position_altitude                  , "cnsnss_pod_position_altitude")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_attitude_roll                      , "cnsnss_pod_attitude_roll")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_attitude_pitch                     , "cnsnss_pod_attitude_pitch")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_attitude_yaw                       , "cnsnss_pod_attitude_yaw")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_field_angle                        , "cnsnss_pod_field_angle")

DECLARE_CONSTANT_QSTRING(cnsnss_pod_use_visible_light                  , "cnsnss_pod_use_visible_light")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_use_infrared_light                 , "cnsnss_pod_use_infrared_light")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_use_laser                          , "cnsnss_pod_use_laser")
DECLARE_CONSTANT_QSTRING(cnsnss_pod_infrared_heat_render_type          , "cnsnss_pod_infrared_heat_render_type")


// conflux feature offset
DECLARE_CONSTANT_QSTRING(cnsnss_geometry_feature_offset                , "cnsnss_geometry_feature_offset")


// course summary parameters
DECLARE_CONSTANT_QSTRING(cnsnss_course_summary_checksum_hashcode_v1    , "cnsnss_course_summary_checksum_hashcode_v1")
DECLARE_CONSTANT_QSTRING(cnsnss_course_summary_timestamp_epoch         , "cnsnss_course_summary_timestamp_epoch")
DECLARE_CONSTANT_QSTRING(cnsnss_course_summary_real_mpxs_total_count   , "cnsnss_course_summary_real_mpxs_total_count")
DECLARE_CONSTANT_QSTRING(cnsnss_course_summary_mpxs_total_count        , "cnsnss_course_summary_mpxs_total_count")

// emergency parameters
DECLARE_CONSTANT_QSTRING(cnsnss_emergency_bearing_angle                 , "cnsnss_emergency_bearing_angle")
DECLARE_CONSTANT_QSTRING(cnsnss_emergency_approaching_height            , "cnsnss_emergency_approaching_height")

DECLARE_CONSTANT_QSTRING(cnsnss_variable_prefix , "cnsnss_")

}

#endif // AOS_KERNEL_GLOBAL_CONSENSUSES_H
