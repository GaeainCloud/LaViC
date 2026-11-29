#include "UavCtbrDynamics.h"

#include "InstagentUtilities.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr double kDegToRad = 3.14159265358979323846 / 180.0;
constexpr double kRadToDeg = 180.0 / 3.14159265358979323846;
constexpr double kMaxStableIntegrationStepSec = 0.02;
}

UavCtbrDynamics::UavCtbrDynamics() = default;

void UavCtbrDynamics::init_constraints(double cruise_speed,
                                       double max_forward_speed,
                                       double min_forward_speed,
                                       double max_roll_rate,
                                       double max_pitch_rate,
                                       double max_yaw_rate,
                                       double max_roll_deg,
                                       double max_pitch_deg,
                                       double max_climb_rate,
                                       double max_descend_rate,
                                       double max_vertical_accel,
                                       double manual_damping,
                                       double hover_position_gain,
                                       double hover_velocity_gain,
                                       double waypoint_acceptance_radius,
                                       double vertical_takeoff_height,
                                       double vertical_landing_height,
                                       AirframeType airframe_type,
                                       double fixed_wing_power_loss_speed_decay,
                                       double fixed_wing_power_loss_min_forward_speed,
                                       double fixed_wing_power_loss_descend_rate,
                                       double rotor_power_loss_speed_decay,
                                       double rotor_power_loss_descend_rate,
                                       double thrust_zero_epsilon)
{
    cruise_speed_ = std::max(0.0, cruise_speed);
    max_forward_speed_ = std::max(cruise_speed_, max_forward_speed);
    min_forward_speed_ = clamp(min_forward_speed, 0.0, max_forward_speed_);
    max_roll_rate_dps_ = std::max(1.0, max_roll_rate);
    max_pitch_rate_dps_ = std::max(1.0, max_pitch_rate);
    max_yaw_rate_dps_ = std::max(1.0, max_yaw_rate);
    max_roll_deg_ = std::max(1.0, max_roll_deg);
    max_pitch_deg_ = std::max(1.0, max_pitch_deg);
    max_climb_rate_mps_ = std::max(0.1, max_climb_rate);
    max_descend_rate_mps_ = std::max(0.1, max_descend_rate);
    max_vertical_accel_mps2_ = std::max(0.1, max_vertical_accel);
    manual_damping_ = std::max(0.1, manual_damping);
    hover_position_gain_ = std::max(0.01, hover_position_gain);
    hover_velocity_gain_ = std::max(0.01, hover_velocity_gain);
    waypoint_acceptance_radius_m_ = std::max(1.0, waypoint_acceptance_radius);
    vertical_takeoff_height_m_ = std::max(1.0, vertical_takeoff_height);
    vertical_landing_height_m_ = vertical_landing_height;
    airframe_type_ = airframe_type;
    fixed_wing_power_loss_speed_decay_mps2_ = std::max(0.0, fixed_wing_power_loss_speed_decay);
    fixed_wing_power_loss_min_forward_speed_mps_ = clamp(fixed_wing_power_loss_min_forward_speed,
                                                         0.0,
                                                         max_forward_speed_);
    fixed_wing_power_loss_descend_rate_mps_ = std::max(0.0, fixed_wing_power_loss_descend_rate);
    rotor_power_loss_speed_decay_mps2_ = std::max(0.0, rotor_power_loss_speed_decay);
    rotor_power_loss_descend_rate_mps_ = std::max(0.0, rotor_power_loss_descend_rate);
    thrust_zero_epsilon_ = std::max(0.0, thrust_zero_epsilon);
}

void UavCtbrDynamics::initialize_state(double lon0,
                                       double lat0,
                                       double hgt0,
                                       double azimuth0_deg)
{
    initialized_ = true;
    current_lon_ = lon0;
    current_lat_ = lat0;
    current_hgt_ = hgt0;
    current_ref_ = 0;
    roll_deg_ = 0.0;
    pitch_deg_ = 0.0;
    yaw_deg_ = normalize_360(azimuth0_deg);
    roll_rate_dps_ = 0.0;
    pitch_rate_dps_ = 0.0;
    yaw_rate_dps_ = 0.0;
    air_vel_n_mps_ = 0.0;
    air_vel_e_mps_ = 0.0;
    vel_u_mps_ = 0.0;
    speed_mps_ = 0.0;
    body_forward_speed_mps_ = 0.0;
    manual_c_ = 0.0;
    manual_t_ = 0.0;
    manual_b_ = 0.0;
    manual_r_ = 0.0;
    auto_thrust_override_active_ = false;
    auto_thrust_override_ = 0.0;
    rotor_power_loss_unrecoverable_ = false;
    power_loss_grounded_ = false;
    mode_ = Idle;
    set_hover_target_current();
}

void UavCtbrDynamics::load_mission_waypoints(const std::vector<Waypoint>& waypoints)
{
    mission_waypoints_ = waypoints;
}

void UavCtbrDynamics::set_environment(double wind_speed_mps,
                                      double wind_dir_deg,
                                      double precipitation_rate,
                                      double visibility_m)
{
    wind_speed_mps_ = std::max(0.0, wind_speed_mps);
    wind_dir_deg_ = normalize_360(wind_dir_deg);
    precipitation_rate_ = std::max(0.0, precipitation_rate);
    visibility_m_ = std::max(0.0, visibility_m);
}

int UavCtbrDynamics::shift_mode(int mode,
                                const std::vector<double>& params,
                                bool perform_immediately)
{
    if (!initialized_) {
        return 1;
    }

    switch (mode) {
    case ManualCTBR:
        if (params.size() < 4) {
            return 2;
        }
        if (is_auto_mode(mode_)) {
            clear_auto_tasks();
        }
        manual_c_ = clamp_unit(params[0]);
        manual_t_ = clamp_unit(params[1]);
        manual_b_ = clamp_unit(params[2]);
        manual_r_ = clamp_unit(params[3]);
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = ManualCTBR;
        return 0;
    case ManualC:
        if (params.empty()) {
            return 2;
        }
        manual_c_ = clamp_unit(params[0]);
        if (is_auto_mode(mode_)) {
            auto_thrust_override_active_ = true;
            auto_thrust_override_ = manual_c_;
            return 0;
        }
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = ManualCTBR;
        return 0;
    case ManualT:
        if (params.empty()) {
            return 2;
        }
        if (is_auto_mode(mode_)) {
            clear_auto_tasks();
        }
        manual_t_ = clamp_unit(params[0]);
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = ManualCTBR;
        return 0;
    case ManualB:
        if (params.empty()) {
            return 2;
        }
        if (is_auto_mode(mode_)) {
            clear_auto_tasks();
        }
        manual_b_ = clamp_unit(params[0]);
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = ManualCTBR;
        return 0;
    case ManualR:
        if (params.empty()) {
            return 2;
        }
        if (is_auto_mode(mode_)) {
            clear_auto_tasks();
        }
        manual_r_ = clamp_unit(params[0]);
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = ManualCTBR;
        return 0;
    case VerticalTakeOff:
        set_hover_target_current();
        vertical_target_hgt_ = current_hgt_ + vertical_takeoff_height_m_;
        if (!params.empty()) {
            vertical_target_hgt_ = params[0];
        }
        mode_ = VerticalTakeOff;
        return 0;
    case VerticalLanding:
        set_hover_target_current();
        vertical_target_hgt_ = vertical_landing_height_m_;
        if (!params.empty()) {
            vertical_target_hgt_ = params[0];
        }
        mode_ = VerticalLanding;
        return 0;
    case Hover:
        if (mode_ == PointFlight || mode_ == WaypointFlight) {
            stash_resume_task();
        }
        set_hover_target_current();
        hover_hgt_ = current_hgt_;
        hover_yaw_deg_ = yaw_deg_;
        mode_ = Hover;
        return 0;
    case Resume:
        if (has_resume_task_ && !resume_waypoints_.empty()) {
            active_waypoints_ = resume_waypoints_;
            mode_ = resume_mode_;
            has_resume_task_ = false;
            return 0;
        }
        mode_ = Hover;
        set_hover_target_current();
        return 0;
    case PointFlight:
        if (params.size() < 3 && mission_waypoints_.empty()) {
            return 2;
        }
        active_waypoints_.clear();
        if (params.size() >= 3) {
            active_waypoints_.push_back({params[0], params[1], params[2]});
        } else {
            active_waypoints_.push_back(mission_waypoints_.front());
        }
        mode_ = PointFlight;
        return 0;
    case WaypointFlight:
        if (params.size() < 3 && mission_waypoints_.empty()) {
            return 2;
        }
        if (perform_immediately || mode_ != WaypointFlight) {
            active_waypoints_.clear();
        }
        if (params.size() >= 3) {
            load_params_as_waypoints(params, !perform_immediately && mode_ == WaypointFlight);
        } else {
            active_waypoints_ = mission_waypoints_;
        }
        if (active_waypoints_.empty()) {
            return 2;
        }
        mode_ = WaypointFlight;
        return 0;
    case Idle:
        clear_auto_tasks();
        auto_thrust_override_active_ = false;
        auto_thrust_override_ = 0.0;
        mode_ = Idle;
        return 0;
    default:
        return 3;
    }
}

void UavCtbrDynamics::step(double dt,
                           double& lon,
                           double& lat,
                           double& hgt,
                           int& ref,
                           double& roll,
                           double& pitch,
                           double& yaw,
                           double& azimuth)
{
    if (!initialized_ || dt <= 0.0) {
        lon = current_lon_;
        lat = current_lat_;
        hgt = current_hgt_;
        ref = current_ref_;
        roll = roll_deg_;
        pitch = pitch_deg_;
        yaw = yaw_deg_;
        azimuth = yaw_deg_;
        return;
    }

    const int substep_count = std::max(1, static_cast<int>(std::ceil(dt / kMaxStableIntegrationStepSec)));
    const double substep_dt = dt / static_cast<double>(substep_count);
    for (int i = 0; i < substep_count; ++i) {
        advance_single_step(substep_dt);
    }

    lon = current_lon_;
    lat = current_lat_;
    hgt = current_hgt_;
    ref = current_ref_;
    roll = roll_deg_;
    pitch = pitch_deg_;
    yaw = yaw_deg_;
    azimuth = yaw_deg_;
}

void UavCtbrDynamics::advance_single_step(double dt)
{
    if (rotor_power_loss_unrecoverable_ || thrust_is_zero()) {
        update_power_loss(dt);
        integrate_position(dt);
        return;
    }

    power_loss_grounded_ = false;

    switch (mode_) {
    case ManualCTBR:
        update_manual(dt);
        break;
    case VerticalTakeOff:
        update_takeoff(dt);
        break;
    case VerticalLanding:
        update_landing(dt);
        break;
    case Hover:
        update_hover(dt);
        break;
    case PointFlight:
        update_point_flight(dt);
        break;
    case WaypointFlight:
        update_waypoint_flight(dt);
        break;
    case Idle:
    default:
        update_hover(dt);
        break;
    }

    integrate_position(dt);
}

int UavCtbrDynamics::get_mode() const
{
    return mode_;
}

double UavCtbrDynamics::get_speed() const
{
    return speed_mps_;
}

bool UavCtbrDynamics::initialized() const
{
    return initialized_;
}

void UavCtbrDynamics::update_manual(double dt)
{
    const double desired_roll_rate = manual_t_ * max_roll_rate_dps_;
    const double desired_pitch_rate = manual_b_ * max_pitch_rate_dps_;
    const double desired_yaw_rate = manual_r_ * max_yaw_rate_dps_;
    update_rates_toward(dt, desired_roll_rate, desired_pitch_rate, desired_yaw_rate);
    const double desired_forward_speed = normalize_forward_speed(std::max(0.0, manual_c_) * max_forward_speed_);
    update_attitude_coupled_velocity(dt, desired_forward_speed, 0.0, 0.45);
}

void UavCtbrDynamics::update_takeoff(double dt)
{
    update_hover_translation(dt, hover_lon_, hover_lat_);
    update_vertical_hold(dt, vertical_target_hgt_);
    update_auto_attitude(dt, hover_yaw_deg_, 0.0, vel_u_mps_, 0.2);

    const double hgt_err = vertical_target_hgt_ - current_hgt_;
    if (std::fabs(hgt_err) < 0.8 && std::fabs(vel_u_mps_) < 0.3) {
        set_hover_target_current();
        mode_ = Hover;
    }
}

void UavCtbrDynamics::update_landing(double dt)
{
    update_hover_translation(dt, hover_lon_, hover_lat_);
    update_vertical_hold(dt, vertical_target_hgt_);
    update_auto_attitude(dt, hover_yaw_deg_, 0.0, vel_u_mps_, 0.2);

    const double hgt_err = current_hgt_ - vertical_target_hgt_;
    if (hgt_err < 0.8 && std::fabs(vel_u_mps_) < 0.3) {
        vel_u_mps_ = 0.0;
        air_vel_n_mps_ = 0.0;
        air_vel_e_mps_ = 0.0;
        set_hover_target_current();
        hover_hgt_ = vertical_target_hgt_;
        hover_yaw_deg_ = yaw_deg_;
        mode_ = Idle;
    }
}

void UavCtbrDynamics::update_hover(double dt)
{
    double target_n = 0.0;
    double target_e = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(hover_lon_, hover_lat_,
                                         current_lon_, current_lat_,
                                         target_n, target_e);

    const double max_hold_speed = std::max(2.0, max_forward_speed_ * 0.4);
    double desired_ground_vn = clamp(target_n * hover_position_gain_, -max_hold_speed, max_hold_speed);
    double desired_ground_ve = clamp(target_e * hover_position_gain_, -max_hold_speed, max_hold_speed);

    double wind_n = 0.0;
    double wind_e = 0.0;
    azimuth_to_unit(wind_dir_deg_, wind_n, wind_e);
    wind_n *= wind_speed_mps_;
    wind_e *= wind_speed_mps_;

    const double desired_air_vn = desired_ground_vn - wind_n;
    const double desired_air_ve = desired_ground_ve - wind_e;
    const double desired_speed = resolve_auto_forward_speed(std::hypot(desired_air_vn, desired_air_ve));

    const double hgt_err = hover_hgt_ - current_hgt_;
    const double desired_vu = clamp(hgt_err * hover_velocity_gain_,
                                    -max_descend_rate_mps_,
                                    max_climb_rate_mps_);

    double dir_n = 0.0;
    double dir_e = 0.0;
    const double air_speed_norm = std::hypot(desired_air_vn, desired_air_ve);
    if (air_speed_norm > 1e-6) {
        dir_n = desired_air_vn / air_speed_norm;
        dir_e = desired_air_ve / air_speed_norm;
    } else if (desired_speed > 1e-6) {
        azimuth_to_unit(hover_yaw_deg_, dir_n, dir_e);
    }

    update_air_velocity_toward(dt, dir_n * desired_speed, dir_e * desired_speed, desired_vu);
    update_auto_attitude(dt, hover_yaw_deg_, desired_speed, desired_vu, 0.45);
}

void UavCtbrDynamics::update_point_flight(double dt)
{
    if (active_waypoints_.empty()) {
        set_hover_target_current();
        mode_ = Hover;
        return;
    }

    const Waypoint& wp = active_waypoints_.front();
    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(wp.lon, wp.lat,
                                         current_lon_, current_lat_,
                                         north_m, east_m);
    const double distance_m = std::hypot(north_m, east_m);
    const double target_azimuth = azimuth_from_vector(north_m, east_m);
    const double desired_speed = resolve_auto_forward_speed(clamp(distance_m * 0.5,
                                                                  min_forward_speed_,
                                                                  max_forward_speed_));

    double dir_n = 0.0;
    double dir_e = 0.0;
    azimuth_to_unit(target_azimuth, dir_n, dir_e);

    double wind_n = 0.0;
    double wind_e = 0.0;
    azimuth_to_unit(wind_dir_deg_, wind_n, wind_e);
    wind_n *= wind_speed_mps_;
    wind_e *= wind_speed_mps_;

    const double desired_air_vn = dir_n * desired_speed - wind_n;
    const double desired_air_ve = dir_e * desired_speed - wind_e;
    const double hgt_err = wp.hgt - current_hgt_;
    const double desired_vu = clamp(hgt_err * 0.6,
                                    -max_descend_rate_mps_,
                                    max_climb_rate_mps_);

    update_air_velocity_toward(dt, desired_air_vn, desired_air_ve, desired_vu);
    update_auto_attitude(dt, target_azimuth, desired_speed, desired_vu, 0.65);
    pop_waypoint_if_reached();
}

void UavCtbrDynamics::update_waypoint_flight(double dt)
{
    if (active_waypoints_.empty()) {
        set_hover_target_current();
        mode_ = Hover;
        return;
    }

    update_point_flight(dt);
    if (active_waypoints_.empty()) {
        set_hover_target_current();
        mode_ = Hover;
    }
}

void UavCtbrDynamics::update_power_loss(double dt)
{
    if (airframe_type_ == Rotor || rotor_power_loss_unrecoverable_) {
        rotor_power_loss_unrecoverable_ = true;
        update_rotor_power_loss(dt);
        return;
    }

    update_fixed_wing_power_loss(dt);
}

void UavCtbrDynamics::update_fixed_wing_power_loss(double dt)
{
    const bool airborne = current_hgt_ > vertical_landing_height_m_ + 1e-6;
    if (current_hgt_ <= vertical_landing_height_m_ + 1e-6
        && std::hypot(air_vel_n_mps_, air_vel_e_mps_) <= 1e-6) {
        air_vel_n_mps_ = 0.0;
        air_vel_e_mps_ = 0.0;
        vel_u_mps_ = 0.0;
        roll_rate_dps_ = 0.0;
        pitch_rate_dps_ = 0.0;
        yaw_rate_dps_ = 0.0;
        power_loss_grounded_ = true;
        return;
    }

    const double horizontal_speed = std::hypot(air_vel_n_mps_, air_vel_e_mps_);
    const double glide_min_speed = airborne
        ? std::max(clamp(min_forward_speed_, 0.0, max_forward_speed_),
                   fixed_wing_power_loss_min_forward_speed_mps_)
        : 0.0;
    const double decayed_horizontal_speed = std::max(0.0,
                                                     horizontal_speed - fixed_wing_power_loss_speed_decay_mps2_ * dt);
    const double next_horizontal_speed = airborne
        ? std::max(decayed_horizontal_speed, glide_min_speed)
        : decayed_horizontal_speed;
    if (horizontal_speed > 1e-6) {
        const double scale = next_horizontal_speed / horizontal_speed;
        air_vel_n_mps_ *= scale;
        air_vel_e_mps_ *= scale;
    } else if (next_horizontal_speed > 1e-6) {
        double dir_n = 0.0;
        double dir_e = 0.0;
        azimuth_to_unit(yaw_deg_, dir_n, dir_e);
        air_vel_n_mps_ = dir_n * next_horizontal_speed;
        air_vel_e_mps_ = dir_e * next_horizontal_speed;
    } else {
        air_vel_n_mps_ = 0.0;
        air_vel_e_mps_ = 0.0;
    }
    body_forward_speed_mps_ = next_horizontal_speed;

    vel_u_mps_ = airborne
        ? -fixed_wing_power_loss_descend_rate_mps_
        : 0.0;

    const double desired_pitch = airborne
        ? -max_pitch_deg_ * 0.35
        : 0.0;
    const double desired_pitch_rate = clamp((desired_pitch - pitch_deg_) * 3.0,
                                            -max_pitch_rate_dps_,
                                            max_pitch_rate_dps_);
    update_rates_toward(dt, 0.0, desired_pitch_rate, 0.0);
}

void UavCtbrDynamics::update_rotor_power_loss(double dt)
{
    if (current_hgt_ <= vertical_landing_height_m_ + 1e-6) {
        air_vel_n_mps_ = 0.0;
        air_vel_e_mps_ = 0.0;
        vel_u_mps_ = 0.0;
        roll_rate_dps_ = 0.0;
        pitch_rate_dps_ = 0.0;
        yaw_rate_dps_ = 0.0;
        power_loss_grounded_ = true;
        return;
    }

    const double horizontal_speed = std::hypot(air_vel_n_mps_, air_vel_e_mps_);
    const double next_horizontal_speed = std::max(0.0,
                                                 horizontal_speed - rotor_power_loss_speed_decay_mps2_ * dt);
    if (horizontal_speed > 1e-6) {
        const double scale = next_horizontal_speed / horizontal_speed;
        air_vel_n_mps_ *= scale;
        air_vel_e_mps_ *= scale;
    } else {
        air_vel_n_mps_ = 0.0;
        air_vel_e_mps_ = 0.0;
    }

    if (next_horizontal_speed <= 1e-3) {
        const double target_down_speed = -rotor_power_loss_descend_rate_mps_;
        const double max_delta = std::max(max_vertical_accel_mps2_,
                                          rotor_power_loss_descend_rate_mps_ * 2.0) * dt;
        vel_u_mps_ += clamp(target_down_speed - vel_u_mps_, -max_delta, max_delta);
    } else {
        const double max_delta = rotor_power_loss_speed_decay_mps2_ * dt;
        vel_u_mps_ += clamp(-vel_u_mps_, -max_delta, max_delta);
    }

    const double desired_roll_rate = clamp(-roll_deg_ * 2.0, -max_roll_rate_dps_, max_roll_rate_dps_);
    const double desired_pitch_rate = clamp(-pitch_deg_ * 2.0, -max_pitch_rate_dps_, max_pitch_rate_dps_);
    update_rates_toward(dt, desired_roll_rate, desired_pitch_rate, 0.0);
}

void UavCtbrDynamics::update_hover_translation(double dt, double target_lon, double target_lat)
{
    double north_m = 0.0;
    double east_m = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(target_lon, target_lat,
                                         current_lon_, current_lat_,
                                         north_m, east_m);

    const double max_hold_speed = std::max(2.0, max_forward_speed_ * 0.35);
    double desired_ground_vn = clamp(north_m * hover_position_gain_, -max_hold_speed, max_hold_speed);
    double desired_ground_ve = clamp(east_m * hover_position_gain_, -max_hold_speed, max_hold_speed);

    double wind_n = 0.0;
    double wind_e = 0.0;
    azimuth_to_unit(wind_dir_deg_, wind_n, wind_e);
    wind_n *= wind_speed_mps_;
    wind_e *= wind_speed_mps_;

    update_air_velocity_toward(dt,
                               desired_ground_vn - wind_n,
                               desired_ground_ve - wind_e,
                               vel_u_mps_);
}

void UavCtbrDynamics::update_vertical_hold(double dt, double target_hgt)
{
    const double hgt_err = target_hgt - current_hgt_;
    const double desired_vu = clamp(hgt_err * hover_velocity_gain_,
                                    -max_descend_rate_mps_,
                                    max_climb_rate_mps_);
    update_air_velocity_toward(dt, air_vel_n_mps_, air_vel_e_mps_, desired_vu);
}

void UavCtbrDynamics::update_auto_attitude(double dt,
                                           double target_azimuth_deg,
                                           double desired_speed_mps,
                                           double desired_climb_rate_mps,
                                           double max_pitch_scale)
{
    const double yaw_err = shortest_angle_diff_deg(yaw_deg_, target_azimuth_deg);
    const double desired_roll = clamp(yaw_err * 0.25,
                                      -max_roll_deg_ * 0.8,
                                      max_roll_deg_ * 0.8);
    const double speed_ratio = max_forward_speed_ > 1e-6
        ? desired_speed_mps / max_forward_speed_
        : 0.0;
    const double climb_reference_speed = std::max({desired_speed_mps, body_forward_speed_mps_, cruise_speed_ * 0.5, 1.0});
    const double climb_ratio = clamp(desired_climb_rate_mps / climb_reference_speed, -1.0, 1.0);
    const double climb_pitch_deg = std::asin(climb_ratio) * kRadToDeg;
    const double speed_pitch_deg = speed_ratio * max_pitch_deg_ * max_pitch_scale;
    const double desired_pitch_cmd = std::fabs(desired_climb_rate_mps) > 0.1
        ? climb_pitch_deg
        : speed_pitch_deg;
    const double desired_pitch = clamp(desired_pitch_cmd,
                                       -max_pitch_deg_ * 0.8,
                                       max_pitch_deg_ * max_pitch_scale);

    const double desired_roll_rate = clamp((desired_roll - roll_deg_) * 3.0,
                                           -max_roll_rate_dps_,
                                           max_roll_rate_dps_);
    const double desired_pitch_rate = clamp((desired_pitch - pitch_deg_) * 3.0,
                                            -max_pitch_rate_dps_,
                                            max_pitch_rate_dps_);
    const double desired_yaw_rate = clamp(yaw_err * 2.0,
                                          -max_yaw_rate_dps_,
                                          max_yaw_rate_dps_);
    update_rates_toward(dt, desired_roll_rate, desired_pitch_rate, desired_yaw_rate);
}

void UavCtbrDynamics::update_attitude_coupled_velocity(double dt,
                                                       double desired_forward_speed_mps,
                                                       double desired_vertical_speed_mps,
                                                       double side_slip_scale)
{
    const double yaw_rad = yaw_deg_ * kDegToRad;
    const double pitch_rad = pitch_deg_ * kDegToRad;
    const double roll_rad = roll_deg_ * kDegToRad;
    const double forward_speed = normalize_forward_speed(desired_forward_speed_mps);
    const double horizontal_speed = forward_speed * std::cos(pitch_rad);
    const double desired_body_right = std::sin(roll_rad) * horizontal_speed * clamp(side_slip_scale, 0.0, 1.0);
    const double desired_vn = horizontal_speed * std::cos(yaw_rad) - desired_body_right * std::sin(yaw_rad);
    const double desired_ve = horizontal_speed * std::sin(yaw_rad) + desired_body_right * std::cos(yaw_rad);
    const double desired_vu = forward_speed * std::sin(pitch_rad) + desired_vertical_speed_mps;
    update_air_velocity_toward(dt, desired_vn, desired_ve, desired_vu);
}

void UavCtbrDynamics::update_rates_toward(double dt,
                                          double desired_roll_rate_dps,
                                          double desired_pitch_rate_dps,
                                          double desired_yaw_rate_dps)
{
    const double rate_gain = 4.0;
    roll_rate_dps_ += (desired_roll_rate_dps - roll_rate_dps_) * clamp(rate_gain * dt, 0.0, 1.0);
    pitch_rate_dps_ += (desired_pitch_rate_dps - pitch_rate_dps_) * clamp(rate_gain * dt, 0.0, 1.0);
    yaw_rate_dps_ += (desired_yaw_rate_dps - yaw_rate_dps_) * clamp(rate_gain * dt, 0.0, 1.0);

    roll_rate_dps_ = clamp(roll_rate_dps_, -max_roll_rate_dps_, max_roll_rate_dps_);
    pitch_rate_dps_ = clamp(pitch_rate_dps_, -max_pitch_rate_dps_, max_pitch_rate_dps_);
    yaw_rate_dps_ = clamp(yaw_rate_dps_, -max_yaw_rate_dps_, max_yaw_rate_dps_);

    roll_deg_ = clamp(roll_deg_ + roll_rate_dps_ * dt, -max_roll_deg_, max_roll_deg_);
    pitch_deg_ = clamp(pitch_deg_ + pitch_rate_dps_ * dt, -max_pitch_deg_, max_pitch_deg_);
    yaw_deg_ = normalize_360(yaw_deg_ + yaw_rate_dps_ * dt);
}

void UavCtbrDynamics::update_air_velocity_toward(double dt,
                                                 double desired_vn_mps,
                                                 double desired_ve_mps,
                                                 double desired_vu_mps)
{
    const double horiz_limit = std::max(1.0, max_forward_speed_);
    desired_vn_mps = clamp(desired_vn_mps, -horiz_limit, horiz_limit);
    desired_ve_mps = clamp(desired_ve_mps, -horiz_limit, horiz_limit);
    desired_vu_mps = clamp(desired_vu_mps, -max_descend_rate_mps_, max_climb_rate_mps_);

    const double max_horiz_accel = std::max(1.0, max_forward_speed_ * 0.8);
    const double max_horiz_delta = max_horiz_accel * dt;
    const double max_vert_delta = max_vertical_accel_mps2_ * dt;

    air_vel_n_mps_ += clamp(desired_vn_mps - air_vel_n_mps_, -max_horiz_delta, max_horiz_delta);
    air_vel_e_mps_ += clamp(desired_ve_mps - air_vel_e_mps_, -max_horiz_delta, max_horiz_delta);
    vel_u_mps_ += clamp(desired_vu_mps - vel_u_mps_, -max_vert_delta, max_vert_delta);

    const double damping = clamp(1.0 - manual_damping_ * 0.05 * dt, 0.0, 1.0);
    air_vel_n_mps_ *= damping;
    air_vel_e_mps_ *= damping;
    vel_u_mps_ *= clamp(1.0 - manual_damping_ * 0.03 * dt, 0.0, 1.0);
    body_forward_speed_mps_ = normalize_forward_speed(std::sqrt(air_vel_n_mps_ * air_vel_n_mps_
                                                                + air_vel_e_mps_ * air_vel_e_mps_
                                                                + vel_u_mps_ * vel_u_mps_));
}

void UavCtbrDynamics::integrate_position(double dt)
{
    if (power_loss_grounded_) {
        current_hgt_ = vertical_landing_height_m_;
        speed_mps_ = 0.0;
        return;
    }

    double wind_n = 0.0;
    double wind_e = 0.0;
    azimuth_to_unit(wind_dir_deg_, wind_n, wind_e);
    wind_n *= wind_speed_mps_;
    wind_e *= wind_speed_mps_;

    const double ground_vn = air_vel_n_mps_ + wind_n;
    const double ground_ve = air_vel_e_mps_ + wind_e;
    const double ground_speed = std::hypot(ground_vn, ground_ve);
    const double ground_dist = ground_speed * dt;

    if (ground_dist > 1e-6) {
        const double azimuth = azimuth_from_vector(ground_vn, ground_ve);
        double next_lon = current_lon_;
        double next_lat = current_lat_;
        iagnt::InstagentUtilities::translate_lon_lat(current_lon_,
                                                     current_lat_,
                                                     ground_dist,
                                                     azimuth,
                                                     next_lon,
                                                     next_lat);
        current_lon_ = next_lon;
        current_lat_ = next_lat;
    }

    current_hgt_ += vel_u_mps_ * dt;
    if (current_hgt_ <= vertical_landing_height_m_) {
        current_hgt_ = vertical_landing_height_m_;
        if (thrust_is_zero() || rotor_power_loss_unrecoverable_) {
            air_vel_n_mps_ = 0.0;
            air_vel_e_mps_ = 0.0;
            vel_u_mps_ = 0.0;
            power_loss_grounded_ = true;
            speed_mps_ = 0.0;
            return;
        }
    }
    speed_mps_ = std::sqrt(ground_vn * ground_vn + ground_ve * ground_ve + vel_u_mps_ * vel_u_mps_);
}

void UavCtbrDynamics::set_hover_target_current()
{
    hover_lon_ = current_lon_;
    hover_lat_ = current_lat_;
    hover_hgt_ = current_hgt_;
    hover_yaw_deg_ = yaw_deg_;
}

void UavCtbrDynamics::stash_resume_task()
{
    resume_waypoints_ = active_waypoints_;
    resume_mode_ = mode_;
    has_resume_task_ = !resume_waypoints_.empty();
}

void UavCtbrDynamics::clear_auto_tasks()
{
    active_waypoints_.clear();
    resume_waypoints_.clear();
    has_resume_task_ = false;
}

void UavCtbrDynamics::pop_waypoint_if_reached()
{
    if (active_waypoints_.empty()) {
        return;
    }

    const Waypoint& wp = active_waypoints_.front();
    const double dist = iagnt::InstagentUtilities::lonlat_distance(current_lon_,
                                                                   current_lat_,
                                                                   wp.lon,
                                                                   wp.lat);
    const double dh = std::fabs(wp.hgt - current_hgt_);
    if (dist <= waypoint_acceptance_radius_m_ && dh <= 3.0) {
        active_waypoints_.erase(active_waypoints_.begin());
    }
}

void UavCtbrDynamics::load_params_as_waypoints(const std::vector<double>& params, bool append)
{
    if (params.size() < 3) {
        return;
    }

    if (!append) {
        active_waypoints_.clear();
    }

    for (size_t i = 0; i + 2 < params.size(); i += 3) {
        active_waypoints_.push_back({params[i], params[i + 1], params[i + 2]});
    }
}

bool UavCtbrDynamics::is_auto_mode(int mode) const
{
    switch (mode) {
    case VerticalTakeOff:
    case VerticalLanding:
    case Hover:
    case Resume:
    case PointFlight:
    case WaypointFlight:
        return true;
    default:
        return false;
    }
}

bool UavCtbrDynamics::thrust_is_zero() const
{
    return effective_thrust_command() <= thrust_zero_epsilon_;
}

double UavCtbrDynamics::effective_thrust_command() const
{
    if (rotor_power_loss_unrecoverable_) {
        return 0.0;
    }

    if (auto_thrust_override_active_) {
        return std::max(0.0, auto_thrust_override_);
    }

    if (mode_ == ManualCTBR) {
        return std::max(0.0, manual_c_);
    }

    return 1.0;
}

double UavCtbrDynamics::resolve_auto_forward_speed(double desired_speed_mps) const
{
    if (auto_thrust_override_active_) {
        return normalize_forward_speed(std::max(0.0, auto_thrust_override_) * max_forward_speed_);
    }
    return normalize_forward_speed(desired_speed_mps);
}

double UavCtbrDynamics::normalize_forward_speed(double speed_mps) const
{
    return clamp(speed_mps, 0.0, max_forward_speed_);
}

double UavCtbrDynamics::clamp(double value, double min_value, double max_value)
{
    return std::max(min_value, std::min(max_value, value));
}

double UavCtbrDynamics::clamp_unit(double value)
{
    return clamp(value, -1.0, 1.0);
}

double UavCtbrDynamics::normalize_360(double deg)
{
    while (deg < 0.0) {
        deg += 360.0;
    }
    while (deg >= 360.0) {
        deg -= 360.0;
    }
    return deg;
}

double UavCtbrDynamics::shortest_angle_diff_deg(double from_deg, double to_deg)
{
    double diff = normalize_360(to_deg) - normalize_360(from_deg);
    while (diff > 180.0) {
        diff -= 360.0;
    }
    while (diff < -180.0) {
        diff += 360.0;
    }
    return diff;
}

double UavCtbrDynamics::azimuth_from_vector(double north_m, double east_m)
{
    return normalize_360(std::atan2(east_m, north_m) * kRadToDeg);
}

void UavCtbrDynamics::azimuth_to_unit(double azimuth_deg, double& north, double& east)
{
    const double rad = azimuth_deg * kDegToRad;
    north = std::cos(rad);
    east = std::sin(rad);
}
