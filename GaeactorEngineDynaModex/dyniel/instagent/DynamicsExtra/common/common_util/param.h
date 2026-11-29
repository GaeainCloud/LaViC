
#pragma once
// #include "instagent_export_globals.h"

#define PI 3.14159
#define PI_2 PI / 2.0

struct Point
{
    double x;
    double y;
    double theta;
};

struct TractorParamConfig
{
    double wheel_base = 2.56;
    double front_edge_to_center = 3.89;
    double back_edge_to_center = 1.04;
    double left_edge_to_center = 1.055;
    double right_edge_to_center = 1.055;
    double length = front_edge_to_center + back_edge_to_center;
    double width = left_edge_to_center + right_edge_to_center;

    double max_kappa = 0.2;
    double step_size = 0.2;
    double safe_buff = 0.5;
};

struct AircraftParamConfig
{
    double wheel_base = 14;
    double front_edge_to_center = 14;
    double back_edge_to_center = 0.0;
    double length = front_edge_to_center + back_edge_to_center;
    double width = 10.0;

    double safe_buff = 0.2;
};

struct HybridAStarConfig
{
    double next_node_num = 10;
    double node_radius = 1.0;
    double step_size = 0.5;
    double xy_grid_resolution = 2.0;
    double phi_grid_resolution = 5.00 / 180.0 * PI;
    double traj_forward_penalty = 1.0;
    double traj_back_penalty = 50.0;
    double traj_gear_switch_penalty = 100.0;
    double traj_steer_penalty = 15.0;
    double traj_steer_change_penalty = 25.0;
    double regional_extension_length = 20.0;
    double obs_dis_penalty = 20.0;

    bool is_aircraft_pushback_planner = false;
    double max_scissors = 85.0 / 180.0 * PI;
    double goal_phi1_error = 5.0 / 180.0 * PI;

    TractorParamConfig tractor_param_config;
    AircraftParamConfig aircraft_param_config;
};

struct AircraftTaxiConfig
{
    double max_speed = 1.0f; // m/s
    double min_speed = -0.5f;
    double max_yaw_rate = 40.0f * PI / 180.0f; // rad/s
    double max_accel = 0.2f;
    double max_dyaw_rate = 40.0f * PI / 180.0f;
    double v_reso = 0.01;
    double yawrate_reso = 0.1f * PI / 180.0f;
    double dt = 0.1f; // s
    double predict_time = 3.0;
    double to_goal_cost_gain = 0.15;
    double speed_cost_gain = 1.0;
    double obstacle_cost_gain = 1.0;

    double wheelbase = 2.0;
    double rear_wheelbase = 1.0;

    double dis_err = 0.5;
    double yaw_err = 0.5;
};
