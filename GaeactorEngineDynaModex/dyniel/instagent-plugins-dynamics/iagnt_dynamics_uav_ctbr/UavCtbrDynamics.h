#ifndef UAVCTBRDYNAMICS_H
#define UAVCTBRDYNAMICS_H

#include <vector>

class UavCtbrDynamics
{
public:
    enum WorkingMode
    {
        VerticalTakeOff = 0,
        VerticalLanding = 1,
        Hover = 2,
        Resume = 3,
        ManualCTBR = 10,
        ManualC = 11,
        ManualT = 12,
        ManualB = 13,
        ManualR = 14,
        PointFlight = 20,
        WaypointFlight = 21,
        Idle = 999
    };

    enum AirframeType
    {
        FixedWing = 0,
        Rotor = 1
    };

    struct Waypoint
    {
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
    };

    UavCtbrDynamics();

    void init_constraints(double cruise_speed,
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
                          double thrust_zero_epsilon);

    void initialize_state(double lon0,
                          double lat0,
                          double hgt0,
                          double azimuth0_deg = 0.0);

    void load_mission_waypoints(const std::vector<Waypoint>& waypoints);
    void set_environment(double wind_speed_mps,
                         double wind_dir_deg,
                         double precipitation_rate,
                         double visibility_m);

    int shift_mode(int mode,
                   const std::vector<double>& params,
                   bool perform_immediately);

    void step(double dt,
              double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& yaw,
              double& azimuth);

    int get_mode() const;
    double get_speed() const;
    bool initialized() const;

private:
    void update_manual(double dt);
    void update_takeoff(double dt);
    void update_landing(double dt);
    void update_hover(double dt);
    void update_point_flight(double dt);
    void update_waypoint_flight(double dt);
    void advance_single_step(double dt);
    void update_power_loss(double dt);
    void update_fixed_wing_power_loss(double dt);
    void update_rotor_power_loss(double dt);

    void update_hover_translation(double dt, double target_lon, double target_lat);
    void update_vertical_hold(double dt, double target_hgt);
    void update_auto_attitude(double dt,
                              double target_azimuth_deg,
                              double desired_speed_mps,
                              double desired_climb_rate_mps,
                              double max_pitch_scale);
    void update_attitude_coupled_velocity(double dt,
                                          double desired_forward_speed_mps,
                                          double desired_vertical_speed_mps = 0.0,
                                          double side_slip_scale = 0.35);
    void update_rates_toward(double dt,
                             double desired_roll_rate_dps,
                             double desired_pitch_rate_dps,
                             double desired_yaw_rate_dps);
    void update_air_velocity_toward(double dt,
                                    double desired_vn_mps,
                                    double desired_ve_mps,
                                    double desired_vu_mps);
    void integrate_position(double dt);

    void set_hover_target_current();
    void stash_resume_task();
    void clear_auto_tasks();
    void pop_waypoint_if_reached();
    void load_params_as_waypoints(const std::vector<double>& params, bool append);
    bool is_auto_mode(int mode) const;
    bool thrust_is_zero() const;
    double effective_thrust_command() const;
    double resolve_auto_forward_speed(double desired_speed_mps) const;
    double normalize_forward_speed(double speed_mps) const;

    static double clamp(double value, double min_value, double max_value);
    static double clamp_unit(double value);
    static double normalize_360(double deg);
    static double shortest_angle_diff_deg(double from_deg, double to_deg);
    static double azimuth_from_vector(double north_m, double east_m);
    static void azimuth_to_unit(double azimuth_deg, double& north, double& east);

private:
    bool initialized_ = false;
    int mode_ = Idle;

    double current_lon_ = 0.0;
    double current_lat_ = 0.0;
    double current_hgt_ = 0.0;
    int current_ref_ = 0;

    double roll_deg_ = 0.0;
    double pitch_deg_ = 0.0;
    double yaw_deg_ = 0.0;

    double roll_rate_dps_ = 0.0;
    double pitch_rate_dps_ = 0.0;
    double yaw_rate_dps_ = 0.0;

    double air_vel_n_mps_ = 0.0;
    double air_vel_e_mps_ = 0.0;
    double vel_u_mps_ = 0.0;
    double speed_mps_ = 0.0;
    double body_forward_speed_mps_ = 0.0;

    double manual_c_ = 0.0;
    double manual_t_ = 0.0;
    double manual_b_ = 0.0;
    double manual_r_ = 0.0;
    bool auto_thrust_override_active_ = false;
    double auto_thrust_override_ = 0.0;
    bool rotor_power_loss_unrecoverable_ = false;
    bool power_loss_grounded_ = false;

    double hover_lon_ = 0.0;
    double hover_lat_ = 0.0;
    double hover_hgt_ = 0.0;
    double hover_yaw_deg_ = 0.0;

    double vertical_target_hgt_ = 0.0;

    std::vector<Waypoint> mission_waypoints_;
    std::vector<Waypoint> active_waypoints_;
    std::vector<Waypoint> resume_waypoints_;
    int resume_mode_ = Idle;
    bool has_resume_task_ = false;

    double wind_speed_mps_ = 0.0;
    double wind_dir_deg_ = 0.0;
    double precipitation_rate_ = 0.0;
    double visibility_m_ = 10000.0;

    double cruise_speed_ = 15.0;
    double max_forward_speed_ = 20.0;
    double min_forward_speed_ = 0.0;
    double max_roll_rate_dps_ = 45.0;
    double max_pitch_rate_dps_ = 45.0;
    double max_yaw_rate_dps_ = 90.0;
    double max_roll_deg_ = 25.0;
    double max_pitch_deg_ = 20.0;
    double max_climb_rate_mps_ = 5.0;
    double max_descend_rate_mps_ = 3.0;
    double max_vertical_accel_mps2_ = 3.0;
    double manual_damping_ = 1.5;
    double hover_position_gain_ = 0.25;
    double hover_velocity_gain_ = 0.8;
    double waypoint_acceptance_radius_m_ = 8.0;
    double vertical_takeoff_height_m_ = 30.0;
    double vertical_landing_height_m_ = 0.0;
    AirframeType airframe_type_ = FixedWing;
    double fixed_wing_power_loss_speed_decay_mps2_ = 1.5;
    double fixed_wing_power_loss_min_forward_speed_mps_ = 2.0;
    double fixed_wing_power_loss_descend_rate_mps_ = 2.0;
    double rotor_power_loss_speed_decay_mps2_ = 20.0;
    double rotor_power_loss_descend_rate_mps_ = 15.0;
    double thrust_zero_epsilon_ = 1e-4;
};

#endif // UAVCTBRDYNAMICS_H
