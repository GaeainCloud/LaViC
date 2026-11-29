#ifndef PX4CTBRSIXDOFMODEL_H
#define PX4CTBRSIXDOFMODEL_H

#include "Px4CtbrMath.h"

#include <QString>

enum class VehicleType
{
    Multicopter,
    FixedWing
};

enum class FlightEnvelopeState
{
    Normal,
    PreStall,
    Stall,
    DeepStall,
    Spin,
    Recovery,
    Impact
};

enum class CrashSeverity
{
    None,
    SafeLanding,
    HardLanding,
    Damaged,
    Destroyed
};

struct Px4CtbrConfig
{
    VehicleType vehicle_type = VehicleType::Multicopter;

    double mass_kg = 1.5;
    double gravity_mps2 = 9.80665;
    double max_thrust_n = 30.0;
    double hover_thrust_norm = 0.5;

    double max_roll_rate_radps = px4_ctbr::kPi;
    double max_pitch_rate_radps = px4_ctbr::kPi;
    double max_yaw_rate_radps = px4_ctbr::kPi;

    double linear_drag_n_per_mps = 0.05;
    double quadratic_drag_n_per_mps2 = 0.02;

    bool fixed_wing_lift_enabled = false;
    double lift_coefficient = 0.0;
    double fixed_wing_lift_slope_per_rad = 4.5;
    double fixed_wing_zero_lift_aoa_deg = 0.0;
    double fixed_wing_stall_aoa_deg = 15.0;
    double fixed_wing_min_lift_coefficient = -0.4;
    double fixed_wing_post_stall_cl_drop_rate = 0.5;
    double fixed_wing_deep_stall_min_cl = 0.4;
    double fixed_wing_min_lift_speed_mps = 3.0;
    double fixed_wing_default_initial_speed_mps = 24.0;
    double fixed_wing_display_azimuth_offset_deg = 0.0;
    double wing_area_m2 = 0.0;
    double air_density_kgpm3 = 1.225;

    double fixed_wing_induced_drag_factor = 0.06;
    double fixed_wing_body_drag_coefficient = 0.0;
    double fixed_wing_stall_drag_linear_n_per_mps = 0.0;
    double fixed_wing_stall_drag_quadratic_n_per_mps2 = 0.0;

    bool loss_control_dynamic_speed_enabled = true;
    double loss_control_min_drag_factor = 0.02;
    double loss_control_stall_drag_factor = 0.25;
    double loss_control_spin_drag_factor = 0.12;
    double loss_control_deep_stall_drag_factor = 0.18;
    double loss_control_gravity_factor = 1.6;
    double loss_control_stall_descent_speed_min_mps = 5.0;
    double loss_control_stall_descent_speed_max_mps = 15.0;
    double loss_control_deep_stall_descent_speed_min_mps = 10.0;
    double loss_control_deep_stall_descent_speed_max_mps = 25.0;
    double loss_control_spin_descent_speed_min_mps = 15.0;
    double loss_control_spin_descent_speed_max_mps = 35.0;
    double loss_control_severe_dive_descent_speed_min_mps = 30.0;
    double loss_control_descent_response = 3.0;
    double loss_control_descent_overspeed_damping = 0.1;

    bool fixed_wing_aero_enabled = true;
    double alpha_pre_stall_deg = 10.0;
    double alpha_crit_deg = 15.0;
    double alpha_recover_deg = 8.0;
    double beta_spin_deg = 18.0;
    double cl_alpha = 4.5;
    double cl_max = 0.8;
    double cl_deep_stall = 0.35;
    double cd0 = 0.04;
    double cd_alpha2 = 0.35;
    double cd_stall = 0.8;
    double cm_stall_nose_down = -0.25;
    double control_authority_min = 0.08;
    double pitch_pre_stall_deg = 45.0;
    double pitch_stall_deg = 70.0;
    double bank_pre_stall_deg = 50.0;
    double bank_stall_deg = 70.0;
    double envelope_risk_pre_stall = 0.55;
    double envelope_risk_stall = 0.82;
    double load_pre_stall_g = 1.8;
    double load_stall_g = 2.7;
    double load_recover_g = 1.55;
    double load_stall_margin_g = 3.0;

    double pre_stall_dwell_s = 0.2;
    double stall_dwell_s = 0.35;
    double deep_stall_dwell_s = 1.0;
    double spin_dwell_s = 0.6;
    double recovery_dwell_s = 0.8;
    int deterministic_disturbance_seed = 0;

    double safe_landing_down_speed_mps = 2.0;
    double hard_landing_down_speed_mps = 5.0;
    double destroyed_down_speed_mps = 12.0;
    double destroyed_horizontal_speed_mps = 35.0;
    double crash_safe_tilt_deg = 15.0;
    double rollover_tilt_deg = 55.0;
    double impact_horizontal_speed_weight = 0.25;
    double impact_hard_landing_speed_mps = 8.0;
    double impact_damage_speed_mps = 16.0;
    double impact_destroyed_speed_mps = 32.0;
    double impact_vertical_destroyed_speed_mps = 18.0;
    double impact_attitude_destroyed_tilt_deg = 45.0;

    double physics_substep_dt_max = 0.04;
    int physics_substep_count_max = 64;
    int high_speed_physics_substep_count_max = 2;
    double high_speed_dynamics_dt_max_s = 0.25;
    double max_runtime_dt = 60.0;

    bool output_attitude_jitter_enabled = true;
    double output_attitude_jitter_roll_deg = 0.45;
    double output_attitude_jitter_pitch_deg = 0.35;
    double output_attitude_jitter_yaw_deg = 0.12;
    double output_attitude_jitter_frequency_hz = 1.6;

    bool clamp_input = true;
};

struct Px4CtbrInput
{
    double thrust_norm = 0.0;
    double roll_rate_radps = 0.0;
    double pitch_rate_radps = 0.0;
    double yaw_rate_radps = 0.0;
};

struct Px4CtbrState
{
    double origin_lon_deg = 0.0;
    double origin_lat_deg = 0.0;
    double origin_hgt_m = 0.0;
    int ref = 0;

    px4_ctbr::Vec3 p_ned_m {0.0, 0.0, 0.0};
    px4_ctbr::Vec3 v_ned_mps {0.0, 0.0, 0.0};
    px4_ctbr::Quat q_nb {1.0, 0.0, 0.0, 0.0};

    double current_lon_deg = 0.0;
    double current_lat_deg = 0.0;
    double current_hgt_m = 0.0;
};

struct Px4CtbrAeroState
{
    px4_ctbr::Vec3 air_velocity_ned {0.0, 0.0, 0.0};
    px4_ctbr::Vec3 air_velocity_body {0.0, 0.0, 0.0};
    double airspeed_mps = 0.0;
    double forward_speed_mps = 0.0;
    double alpha_rad = 0.0;
    double beta_rad = 0.0;
    double qbar = 0.0;
    double cl = 0.0;
    double cd = 0.0;
    double cm = 0.0;
    double stall_margin = 1.0;
    double envelope_risk = 0.0;
    double control_authority = 1.0;
    double sink_rate_mps = 0.0;
    double load_factor = 1.0;
    FlightEnvelopeState envelope_state = FlightEnvelopeState::Normal;
};

struct Px4CtbrEnvelopeTimers
{
    double pre_stall_s = 0.0;
    double stall_s = 0.0;
    double deep_stall_s = 0.0;
    double spin_s = 0.0;
    double recovery_s = 0.0;
};

struct CrashOutcome
{
    CrashSeverity severity = CrashSeverity::None;
    QString cause;
    QString loss_control_mode;
    double ground_elevation_m = 0.0;
    double configured_glide_speed_mps = 0.0;
    double ground_speed_mps = 0.0;
    double vertical_speed_mps = 0.0;
    double horizontal_speed_mps = 0.0;
    double impact_speed_mps = 0.0;
    double impact_energy_j = 0.0;
    double angular_rate_norm_radps = 0.0;
    double roll_deg = 0.0;
    double pitch_deg = 0.0;
};

const char* flightEnvelopeStateName(FlightEnvelopeState state);
const char* crashSeverityName(CrashSeverity severity);

class Px4CtbrSixDofModel
{
public:
    void configure(const Px4CtbrConfig& cfg);
    const Px4CtbrConfig& config() const;

    void resetFromLla(double lon_deg,
                      double lat_deg,
                      double hgt_m,
                      int ref,
                      double roll_deg,
                      double pitch_deg,
                      double azimuth_deg);

    void setInput(const Px4CtbrInput& input);
    Px4CtbrInput input() const;
    void setWindNedMps(const px4_ctbr::Vec3& wind_ned_mps);
    px4_ctbr::Vec3 windNedMps() const;
    void setWindDriftNedMps(const px4_ctbr::Vec3& wind_drift_ned_mps);
    px4_ctbr::Vec3 windDriftNedMps() const;
    void setVelocityNedMps(const px4_ctbr::Vec3& velocity_ned_mps);

    void integrate(double dt_s);
    void integrate(double dt_s, int physics_substep_count_max_override);
    void integrateFixedWingStallGlide(double dt_s,
                                      double glide_speed_mps,
                                      double sink_rate_mps);
    void integrateFixedWingStallGlide(double dt_s,
                                      double glide_speed_mps,
                                      double sink_rate_mps,
                                      int physics_substep_count_max_override);

    Px4CtbrState state() const;
    Px4CtbrAeroState aeroState() const;
    CrashOutcome crashOutcome() const;
    void clearCrashOutcome();
    CrashOutcome evaluateCrashContact(double ground_elevation_m,
                                      double roll_deg,
                                      double pitch_deg);
    Px4CtbrInput lastRequestedInput() const;
    Px4CtbrInput lastEffectiveInput() const;
    double speedMps() const;
    double verticalSpeedDownMps() const;
    double horizontalSpeedMps() const;
    double angularRateNormRadps() const;
    void stopMotion();
    void constrainToAltitudeFloor(double floor_hgt_m);

    void toOutput(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref,
                  double& roll,
                  double& pitch,
                  double& azimuth) const;
    void advanceOutputAttitudeJitter(double dt_s);
    void applyOutputAttitudeJitter(double& roll, double& pitch, double& azimuth) const;

private:
    void integrateSingleStep(double dt_s);
    Px4CtbrInput sanitizedInput(const Px4CtbrInput& input) const;
    void computeAirData();
    void updateEnvelopeState(double dt_s, const Px4CtbrInput& requested_input);
    void updateControlAuthority();
    Px4CtbrInput effectiveInput(const Px4CtbrInput& requested_input) const;
    double liftCoefficient(double alpha_rad) const;
    double dragCoefficient(double alpha_rad, double beta_rad) const;
    double pitchMomentCoefficient(double alpha_rad) const;
    double deterministicDisturbanceSign() const;
    double qbarMin() const;
    double qbarNominal() const;
    void updateDerivedOutput();

private:
    Px4CtbrConfig cfg_;
    Px4CtbrInput input_;
    Px4CtbrInput last_requested_input_;
    Px4CtbrInput last_effective_input_;
    Px4CtbrState state_;
    Px4CtbrAeroState aero_;
    Px4CtbrEnvelopeTimers envelope_timers_;
    CrashOutcome crash_outcome_;
    px4_ctbr::Vec3 wind_ned_mps_ {0.0, 0.0, 0.0};
    px4_ctbr::Vec3 wind_drift_ned_mps_ {0.0, 0.0, 0.0};
    double output_attitude_jitter_time_s_ = 0.0;
};

#endif // PX4CTBRSIXDOFMODEL_H
