#include "Px4CtbrSixDofModel.h"

#include "InstagentUtilities.h"

#include <algorithm>
#include <cmath>

using namespace px4_ctbr;

namespace {
constexpr double kMinMassKg = 1e-6;
constexpr double kMinSubstepDt = 1e-4;
constexpr double kMaxOutputAttitudeJitterDeg = 2.0;
constexpr double kMaxOutputAttitudeJitterHz = 8.0;
constexpr double kOutputJitterTimeWrapS = 3600.0;
constexpr double kMinAirspeedForAngles = 0.1;
constexpr double kMinFixedWingAirspeedLimitMps = 80.0;

double finiteOr(double value, double fallback)
{
    return std::isfinite(value) ? value : fallback;
}

double outputAttitudeJitterWave(double time_s, double frequency_hz)
{
    const double omega_t = 2.0 * kPi * frequency_hz * time_s;
    return (std::sin(omega_t) + 0.35 * std::sin(omega_t * 2.3)) / 1.35;
}

double smoothstep(double edge0, double edge1, double value)
{
    if (edge1 <= edge0) {
        return value >= edge1 ? 1.0 : 0.0;
    }
    const double t = clamp((value - edge0) / (edge1 - edge0), 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

int physicsSubstepCount(const Px4CtbrConfig& cfg,
                        double clamped_dt_s,
                        int physics_substep_count_max_override = -1)
{
    const int required_substeps = std::max(
        1,
        static_cast<int>(std::ceil(clamped_dt_s / cfg.physics_substep_dt_max)));
    const int count_max = physics_substep_count_max_override >= 0
        ? physics_substep_count_max_override
        : cfg.physics_substep_count_max;
    if (count_max <= 0) {
        return required_substeps;
    }

    return std::min(required_substeps, count_max);
}

double envelopeStateFactor(FlightEnvelopeState state)
{
    switch (state) {
    case FlightEnvelopeState::Normal:
        return 1.0;
    case FlightEnvelopeState::PreStall:
        return 0.75;
    case FlightEnvelopeState::Stall:
        return 0.35;
    case FlightEnvelopeState::DeepStall:
        return 0.14;
    case FlightEnvelopeState::Spin:
        return 0.10;
    case FlightEnvelopeState::Recovery:
        return 0.60;
    case FlightEnvelopeState::Impact:
    default:
        return 0.0;
    }
}

double envelopeStateLossFloor(FlightEnvelopeState state)
{
    switch (state) {
    case FlightEnvelopeState::PreStall:
        return 0.20;
    case FlightEnvelopeState::Stall:
        return 0.82;
    case FlightEnvelopeState::DeepStall:
    case FlightEnvelopeState::Spin:
        return 1.0;
    case FlightEnvelopeState::Recovery:
        return 0.20;
    case FlightEnvelopeState::Normal:
    case FlightEnvelopeState::Impact:
    default:
        return 0.0;
    }
}

double fixedWingEnvelopeLossIntensity(const Px4CtbrConfig& cfg, const Px4CtbrAeroState& aero)
{
    const double state_floor = envelopeStateLossFloor(aero.envelope_state);
    if (aero.envelope_state == FlightEnvelopeState::Normal) {
        return 0.0;
    }

    const double alpha_pre = cfg.alpha_pre_stall_deg * kDegToRad;
    const double alpha_deep = std::max(cfg.alpha_crit_deg * kDegToRad * 1.8,
                                       (cfg.alpha_crit_deg + 10.0) * kDegToRad);
    const double alpha_intensity = smoothstep(alpha_pre, alpha_deep, std::fabs(aero.alpha_rad));
    const double beta_spin = std::max(1.0 * kDegToRad, cfg.beta_spin_deg * kDegToRad);
    const double beta_intensity = smoothstep(beta_spin * 0.55,
                                             beta_spin * 1.35,
                                             std::fabs(aero.beta_rad));
    const double load_intensity = smoothstep(1.7, 4.0, aero.load_factor);
    const double risk_intensity = smoothstep(cfg.envelope_risk_pre_stall,
                                             cfg.envelope_risk_stall,
                                             aero.envelope_risk);
    const double measured_intensity = std::max(std::max(alpha_intensity, beta_intensity),
                                               std::max(load_intensity, risk_intensity));
    const double measured_weight = aero.envelope_state == FlightEnvelopeState::PreStall ? 0.35 : 1.0;
    return clamp(std::max(state_floor, measured_intensity * measured_weight),
                 0.0,
                 1.0);
}

QString lossControlModeForEnvelopeState(FlightEnvelopeState state)
{
    switch (state) {
    case FlightEnvelopeState::Stall:
        return QStringLiteral("dynamic_stall");
    case FlightEnvelopeState::DeepStall:
        return QStringLiteral("dynamic_deep_stall");
    case FlightEnvelopeState::Spin:
        return QStringLiteral("dynamic_spin");
    case FlightEnvelopeState::Recovery:
        return QStringLiteral("recovery_glide");
    case FlightEnvelopeState::Impact:
        return QStringLiteral("impact");
    case FlightEnvelopeState::Normal:
    case FlightEnvelopeState::PreStall:
    default:
        return QStringLiteral("none");
    }
}

double lossControlDragFactor(const Px4CtbrConfig& cfg, FlightEnvelopeState state)
{
    if (!cfg.loss_control_dynamic_speed_enabled) {
        return 0.0;
    }

    const double min_factor = std::max(0.0, cfg.loss_control_min_drag_factor);
    switch (state) {
    case FlightEnvelopeState::Stall:
        return std::max(min_factor, cfg.loss_control_stall_drag_factor);
    case FlightEnvelopeState::DeepStall:
        return std::max(min_factor, cfg.loss_control_deep_stall_drag_factor);
    case FlightEnvelopeState::Spin:
        return std::max(min_factor, cfg.loss_control_spin_drag_factor);
    default:
        return 0.0;
    }
}

bool lossControlDescentSpeedRange(const Px4CtbrConfig& cfg,
                                  FlightEnvelopeState state,
                                  double& min_speed_mps,
                                  double& max_speed_mps)
{
    switch (state) {
    case FlightEnvelopeState::Stall:
        min_speed_mps = cfg.loss_control_stall_descent_speed_min_mps;
        max_speed_mps = cfg.loss_control_stall_descent_speed_max_mps;
        return true;
    case FlightEnvelopeState::DeepStall:
        min_speed_mps = cfg.loss_control_deep_stall_descent_speed_min_mps;
        max_speed_mps = cfg.loss_control_deep_stall_descent_speed_max_mps;
        return true;
    case FlightEnvelopeState::Spin:
        min_speed_mps = cfg.loss_control_spin_descent_speed_min_mps;
        max_speed_mps = cfg.loss_control_spin_descent_speed_max_mps;
        return true;
    default:
        min_speed_mps = 0.0;
        max_speed_mps = 0.0;
        return false;
    }
}

double qbarMinForConfig(const Px4CtbrConfig& cfg)
{
    const double min_speed = std::max(kMinAirspeedForAngles, cfg.fixed_wing_min_lift_speed_mps);
    const double configured_qbar = 0.5 * cfg.air_density_kgpm3 * min_speed * min_speed;
    if (cfg.wing_area_m2 <= 0.0 || cfg.cl_max <= 0.0) {
        return configured_qbar;
    }

    const double weight_n = std::max(kMinMassKg, cfg.mass_kg) * cfg.gravity_mps2;
    const double lift_limited_qbar = weight_n / (cfg.wing_area_m2 * cfg.cl_max);
    return std::max(configured_qbar, lift_limited_qbar);
}

double qbarNominalForConfig(const Px4CtbrConfig& cfg)
{
    const double min_speed = std::max(kMinAirspeedForAngles, cfg.fixed_wing_min_lift_speed_mps);
    const double nominal_speed = std::max(min_speed + 8.0, min_speed * 2.5);
    const double configured_qbar = 0.5 * cfg.air_density_kgpm3 * nominal_speed * nominal_speed;
    return std::max(configured_qbar, qbarMinForConfig(cfg) * 4.0);
}

double stallMarginRisk(double stall_margin)
{
    return smoothstep(0.0, 1.0, clamp((0.80 - stall_margin) / 0.75, 0.0, 1.0));
}

double fixedWingEnvelopeRisk(const Px4CtbrConfig& cfg,
                             const Px4CtbrAeroState& aero,
                             double roll_deg,
                             double pitch_deg)
{
    const double alpha_pre = cfg.alpha_pre_stall_deg * kDegToRad;
    const double alpha_crit = std::max(alpha_pre + 0.5 * kDegToRad,
                                       cfg.alpha_crit_deg * kDegToRad);
    const double alpha_risk = smoothstep(alpha_pre, alpha_crit, std::fabs(aero.alpha_rad));
    const double qbar_risk = 1.0 - smoothstep(qbarMinForConfig(cfg),
                                              qbarNominalForConfig(cfg),
                                              aero.qbar);
    const double bank_risk_onset = std::max(0.0, cfg.bank_pre_stall_deg - 8.0);
    const double bank_risk = smoothstep(bank_risk_onset,
                                        cfg.bank_stall_deg,
                                        std::fabs(roll_deg));
    const double load_risk = smoothstep(1.6, 3.0, aero.load_factor);
    const double margin_risk = stallMarginRisk(aero.stall_margin);
    const double pitch_risk_onset = std::max(0.0, cfg.pitch_pre_stall_deg - 8.0);
    const double pitch_risk = smoothstep(pitch_risk_onset,
                                         cfg.pitch_stall_deg,
                                         std::max(0.0, pitch_deg));
    const double weighted = 0.22 * alpha_risk
        + 0.16 * qbar_risk
        + 0.16 * bank_risk
        + 0.14 * load_risk
        + 0.18 * margin_risk
        + 0.14 * pitch_risk;
    return clamp(std::max(weighted,
                          std::max(alpha_risk,
                                   std::max(0.90 * pitch_risk,
                                            std::max(0.90 * bank_risk,
                                                     std::max(0.90 * margin_risk,
                                                              std::max(0.85 * qbar_risk,
                                                                       0.85 * load_risk)))))),
                 0.0,
                 1.0);
}
}

const char* flightEnvelopeStateName(FlightEnvelopeState state)
{
    switch (state) {
    case FlightEnvelopeState::Normal:
        return "Normal";
    case FlightEnvelopeState::PreStall:
        return "PreStall";
    case FlightEnvelopeState::Stall:
        return "Stall";
    case FlightEnvelopeState::DeepStall:
        return "DeepStall";
    case FlightEnvelopeState::Spin:
        return "Spin";
    case FlightEnvelopeState::Recovery:
        return "Recovery";
    case FlightEnvelopeState::Impact:
        return "Impact";
    default:
        return "Unknown";
    }
}

const char* crashSeverityName(CrashSeverity severity)
{
    switch (severity) {
    case CrashSeverity::None:
        return "None";
    case CrashSeverity::SafeLanding:
        return "SafeLanding";
    case CrashSeverity::HardLanding:
        return "HardLanding";
    case CrashSeverity::Damaged:
        return "Damaged";
    case CrashSeverity::Destroyed:
        return "Destroyed";
    default:
        return "Unknown";
    }
}

void Px4CtbrSixDofModel::configure(const Px4CtbrConfig& cfg)
{
    cfg_ = cfg;
    cfg_.mass_kg = std::max(kMinMassKg, finiteOr(cfg_.mass_kg, 1.5));
    cfg_.gravity_mps2 = std::max(0.0, finiteOr(cfg_.gravity_mps2, 9.80665));
    cfg_.max_thrust_n = std::max(0.0, finiteOr(cfg_.max_thrust_n, 30.0));
    cfg_.hover_thrust_norm = clamp(finiteOr(cfg_.hover_thrust_norm, 0.5), 0.0, 1.0);
    cfg_.max_roll_rate_radps = std::max(0.0, finiteOr(cfg_.max_roll_rate_radps, kPi));
    cfg_.max_pitch_rate_radps = std::max(0.0, finiteOr(cfg_.max_pitch_rate_radps, kPi));
    cfg_.max_yaw_rate_radps = std::max(0.0, finiteOr(cfg_.max_yaw_rate_radps, kPi));
    cfg_.linear_drag_n_per_mps = std::max(0.0, finiteOr(cfg_.linear_drag_n_per_mps, 0.05));
    cfg_.quadratic_drag_n_per_mps2 = std::max(0.0, finiteOr(cfg_.quadratic_drag_n_per_mps2, 0.02));
    cfg_.lift_coefficient = std::max(0.0, finiteOr(cfg_.lift_coefficient, 0.0));
    cfg_.fixed_wing_lift_slope_per_rad = std::max(0.0, finiteOr(cfg_.fixed_wing_lift_slope_per_rad, 4.5));
    cfg_.fixed_wing_zero_lift_aoa_deg = clamp(finiteOr(cfg_.fixed_wing_zero_lift_aoa_deg, 0.0), -20.0, 20.0);
    cfg_.fixed_wing_stall_aoa_deg = clamp(finiteOr(cfg_.fixed_wing_stall_aoa_deg, 15.0), 1.0, 45.0);
    cfg_.fixed_wing_min_lift_coefficient = clamp(finiteOr(cfg_.fixed_wing_min_lift_coefficient, -0.4),
                                                -cfg_.lift_coefficient,
                                                cfg_.lift_coefficient);
    cfg_.fixed_wing_post_stall_cl_drop_rate = std::max(0.0, finiteOr(cfg_.fixed_wing_post_stall_cl_drop_rate, 0.5));
    cfg_.fixed_wing_deep_stall_min_cl = clamp(finiteOr(cfg_.fixed_wing_deep_stall_min_cl, 0.4),
                                              0.0,
                                              cfg_.lift_coefficient);
    cfg_.fixed_wing_min_lift_speed_mps = std::max(0.0, finiteOr(cfg_.fixed_wing_min_lift_speed_mps, 3.0));
    cfg_.fixed_wing_default_initial_speed_mps = std::max(0.0,
                                                         finiteOr(cfg_.fixed_wing_default_initial_speed_mps, 24.0));
    cfg_.fixed_wing_display_azimuth_offset_deg = finiteOr(cfg_.fixed_wing_display_azimuth_offset_deg, 0.0);
    cfg_.wing_area_m2 = std::max(0.0, finiteOr(cfg_.wing_area_m2, 0.0));
    cfg_.air_density_kgpm3 = std::max(0.0, finiteOr(cfg_.air_density_kgpm3, 1.225));
    cfg_.fixed_wing_induced_drag_factor = std::max(0.0, finiteOr(cfg_.fixed_wing_induced_drag_factor, 0.06));
    cfg_.fixed_wing_body_drag_coefficient = std::max(0.0, finiteOr(cfg_.fixed_wing_body_drag_coefficient, 0.0));
    cfg_.fixed_wing_stall_drag_linear_n_per_mps = std::max(0.0,
                                                           finiteOr(cfg_.fixed_wing_stall_drag_linear_n_per_mps, 0.0));
    cfg_.fixed_wing_stall_drag_quadratic_n_per_mps2 = std::max(0.0,
                                                               finiteOr(cfg_.fixed_wing_stall_drag_quadratic_n_per_mps2, 0.0));
    cfg_.loss_control_min_drag_factor = std::max(0.0,
                                                 finiteOr(cfg_.loss_control_min_drag_factor, 0.02));
    cfg_.loss_control_stall_drag_factor = std::max(cfg_.loss_control_min_drag_factor,
                                                   finiteOr(cfg_.loss_control_stall_drag_factor, 0.25));
    cfg_.loss_control_spin_drag_factor = std::max(cfg_.loss_control_min_drag_factor,
                                                  finiteOr(cfg_.loss_control_spin_drag_factor, 0.12));
    cfg_.loss_control_deep_stall_drag_factor = std::max(cfg_.loss_control_min_drag_factor,
                                                        finiteOr(cfg_.loss_control_deep_stall_drag_factor, 0.18));
    cfg_.loss_control_gravity_factor = clamp(finiteOr(cfg_.loss_control_gravity_factor, 1.6),
                                             0.0,
                                             2.5);
    cfg_.loss_control_stall_descent_speed_min_mps = std::max(
        0.0,
        finiteOr(cfg_.loss_control_stall_descent_speed_min_mps, 5.0));
    cfg_.loss_control_stall_descent_speed_max_mps = std::max(
        cfg_.loss_control_stall_descent_speed_min_mps,
        finiteOr(cfg_.loss_control_stall_descent_speed_max_mps, 15.0));
    cfg_.loss_control_deep_stall_descent_speed_min_mps = std::max(
        0.0,
        finiteOr(cfg_.loss_control_deep_stall_descent_speed_min_mps, 10.0));
    cfg_.loss_control_deep_stall_descent_speed_max_mps = std::max(
        cfg_.loss_control_deep_stall_descent_speed_min_mps,
        finiteOr(cfg_.loss_control_deep_stall_descent_speed_max_mps, 25.0));
    cfg_.loss_control_spin_descent_speed_min_mps = std::max(
        0.0,
        finiteOr(cfg_.loss_control_spin_descent_speed_min_mps, 15.0));
    cfg_.loss_control_spin_descent_speed_max_mps = std::max(
        cfg_.loss_control_spin_descent_speed_min_mps,
        finiteOr(cfg_.loss_control_spin_descent_speed_max_mps, 35.0));
    cfg_.loss_control_severe_dive_descent_speed_min_mps = std::max(
        0.0,
        finiteOr(cfg_.loss_control_severe_dive_descent_speed_min_mps, 30.0));
    cfg_.loss_control_descent_response = clamp(
        finiteOr(cfg_.loss_control_descent_response, 3.0),
        0.0,
        8.0);
    cfg_.loss_control_descent_overspeed_damping = clamp(
        finiteOr(cfg_.loss_control_descent_overspeed_damping, 0.1),
        0.0,
        3.0);
    cfg_.alpha_pre_stall_deg = clamp(finiteOr(cfg_.alpha_pre_stall_deg, 10.0), 0.5, 80.0);
    cfg_.alpha_crit_deg = clamp(finiteOr(cfg_.alpha_crit_deg, cfg_.fixed_wing_stall_aoa_deg),
                                cfg_.alpha_pre_stall_deg,
                                85.0);
    cfg_.alpha_recover_deg = clamp(finiteOr(cfg_.alpha_recover_deg, 8.0),
                                   0.0,
                                   std::max(0.1, cfg_.alpha_pre_stall_deg));
    cfg_.beta_spin_deg = clamp(finiteOr(cfg_.beta_spin_deg, 18.0), 1.0, 89.0);
    cfg_.cl_alpha = std::max(0.0, finiteOr(cfg_.cl_alpha, cfg_.fixed_wing_lift_slope_per_rad));
    cfg_.cl_max = std::max(0.0, finiteOr(cfg_.cl_max, cfg_.lift_coefficient));
    cfg_.cl_deep_stall = clamp(finiteOr(cfg_.cl_deep_stall, cfg_.fixed_wing_deep_stall_min_cl),
                               0.0,
                               std::max(cfg_.cl_max, cfg_.lift_coefficient));
    cfg_.cd0 = std::max(0.0, finiteOr(cfg_.cd0, 0.04));
    cfg_.cd_alpha2 = std::max(0.0, finiteOr(cfg_.cd_alpha2, 0.35));
    cfg_.cd_stall = std::max(0.0, finiteOr(cfg_.cd_stall, 0.8));
    cfg_.cm_stall_nose_down = clamp(finiteOr(cfg_.cm_stall_nose_down, -0.25), -2.0, 2.0);
    cfg_.control_authority_min = clamp(finiteOr(cfg_.control_authority_min, 0.08), 0.0, 1.0);
    cfg_.pitch_pre_stall_deg = clamp(finiteOr(cfg_.pitch_pre_stall_deg, 45.0), 0.0, 89.0);
    cfg_.pitch_stall_deg = clamp(finiteOr(cfg_.pitch_stall_deg, 70.0),
                                  cfg_.pitch_pre_stall_deg,
                                  89.0);
    cfg_.bank_pre_stall_deg = clamp(finiteOr(cfg_.bank_pre_stall_deg, 50.0), 0.0, 89.0);
    cfg_.bank_stall_deg = clamp(finiteOr(cfg_.bank_stall_deg, 70.0),
                                 cfg_.bank_pre_stall_deg,
                                 89.0);
    cfg_.envelope_risk_pre_stall = clamp(finiteOr(cfg_.envelope_risk_pre_stall, 0.55), 0.0, 1.0);
    cfg_.envelope_risk_stall = clamp(finiteOr(cfg_.envelope_risk_stall, 0.82),
                                      cfg_.envelope_risk_pre_stall,
                                      1.0);
    cfg_.pre_stall_dwell_s = std::max(0.0, finiteOr(cfg_.pre_stall_dwell_s, 0.2));
    cfg_.stall_dwell_s = std::max(0.0, finiteOr(cfg_.stall_dwell_s, 0.35));
    cfg_.deep_stall_dwell_s = std::max(0.0, finiteOr(cfg_.deep_stall_dwell_s, 1.0));
    cfg_.spin_dwell_s = std::max(0.0, finiteOr(cfg_.spin_dwell_s, 0.6));
    cfg_.recovery_dwell_s = std::max(0.0, finiteOr(cfg_.recovery_dwell_s, 0.8));
    cfg_.safe_landing_down_speed_mps = std::max(0.0, finiteOr(cfg_.safe_landing_down_speed_mps, 2.0));
    cfg_.hard_landing_down_speed_mps = std::max(cfg_.safe_landing_down_speed_mps,
                                                finiteOr(cfg_.hard_landing_down_speed_mps, 5.0));
    cfg_.destroyed_down_speed_mps = std::max(cfg_.hard_landing_down_speed_mps,
                                             finiteOr(cfg_.destroyed_down_speed_mps, 12.0));
    cfg_.destroyed_horizontal_speed_mps = std::max(0.0, finiteOr(cfg_.destroyed_horizontal_speed_mps, 35.0));
    cfg_.crash_safe_tilt_deg = clamp(finiteOr(cfg_.crash_safe_tilt_deg, 15.0), 0.0, 90.0);
    cfg_.rollover_tilt_deg = clamp(finiteOr(cfg_.rollover_tilt_deg, 55.0), cfg_.crash_safe_tilt_deg, 180.0);
    cfg_.impact_horizontal_speed_weight = std::max(0.0, finiteOr(cfg_.impact_horizontal_speed_weight, 0.25));
    cfg_.impact_hard_landing_speed_mps = std::max(0.0,
                                                  finiteOr(cfg_.impact_hard_landing_speed_mps, 8.0));
    cfg_.impact_damage_speed_mps = std::max(cfg_.impact_hard_landing_speed_mps,
                                            finiteOr(cfg_.impact_damage_speed_mps, 16.0));
    cfg_.impact_destroyed_speed_mps = std::max(cfg_.impact_damage_speed_mps,
                                               finiteOr(cfg_.impact_destroyed_speed_mps, 32.0));
    cfg_.impact_vertical_destroyed_speed_mps = std::max(cfg_.safe_landing_down_speed_mps,
                                                        finiteOr(cfg_.impact_vertical_destroyed_speed_mps, 18.0));
    cfg_.impact_attitude_destroyed_tilt_deg = clamp(finiteOr(cfg_.impact_attitude_destroyed_tilt_deg, 45.0),
                                                    cfg_.crash_safe_tilt_deg,
                                                    180.0);
    cfg_.physics_substep_dt_max = std::max(kMinSubstepDt, finiteOr(cfg_.physics_substep_dt_max, 0.04));
    cfg_.physics_substep_count_max = std::max(0, cfg_.physics_substep_count_max);
    cfg_.high_speed_physics_substep_count_max = std::max(0, cfg_.high_speed_physics_substep_count_max);
    cfg_.high_speed_dynamics_dt_max_s = std::max(0.0, finiteOr(cfg_.high_speed_dynamics_dt_max_s, 0.25));
    cfg_.max_runtime_dt = std::max(cfg_.physics_substep_dt_max, finiteOr(cfg_.max_runtime_dt, 60.0));
    cfg_.output_attitude_jitter_roll_deg = clamp(finiteOr(cfg_.output_attitude_jitter_roll_deg, 0.45),
                                                 0.0,
                                                 kMaxOutputAttitudeJitterDeg);
    cfg_.output_attitude_jitter_pitch_deg = clamp(finiteOr(cfg_.output_attitude_jitter_pitch_deg, 0.35),
                                                  0.0,
                                                  kMaxOutputAttitudeJitterDeg);
    cfg_.output_attitude_jitter_yaw_deg = clamp(finiteOr(cfg_.output_attitude_jitter_yaw_deg, 0.12),
                                                0.0,
                                                kMaxOutputAttitudeJitterDeg);
    cfg_.output_attitude_jitter_frequency_hz = clamp(finiteOr(cfg_.output_attitude_jitter_frequency_hz, 1.6),
                                                     0.0,
                                                     kMaxOutputAttitudeJitterHz);
    input_ = sanitizedInput(input_);
}

const Px4CtbrConfig& Px4CtbrSixDofModel::config() const
{
    return cfg_;
}

void Px4CtbrSixDofModel::resetFromLla(double lon_deg,
                                      double lat_deg,
                                      double hgt_m,
                                      int ref,
                                      double roll_deg,
                                      double pitch_deg,
                                      double azimuth_deg)
{
    state_.origin_lon_deg = finiteOr(lon_deg, 0.0);
    state_.origin_lat_deg = finiteOr(lat_deg, 0.0);
    state_.origin_hgt_m = finiteOr(hgt_m, 0.0);
    state_.ref = ref;
    state_.p_ned_m = {};
    state_.v_ned_mps = {};
    // Fixed-wing UI roll is positive for visible left bank; internal FRD roll is opposite.
    const double output_roll_deg = finiteOr(roll_deg, 0.0);
    const double body_roll_deg = (cfg_.vehicle_type == VehicleType::FixedWing)
        ? -output_roll_deg
        : output_roll_deg;
    state_.q_nb = quatFromEulerDeg(body_roll_deg,
                                   finiteOr(pitch_deg, 0.0),
                                   finiteOr(azimuth_deg, 0.0));
    output_attitude_jitter_time_s_ = 0.0;
    aero_ = {};
    envelope_timers_ = {};
    crash_outcome_ = {};
    last_requested_input_ = {};
    last_effective_input_ = {};
    updateDerivedOutput();
    computeAirData();
}

void Px4CtbrSixDofModel::setInput(const Px4CtbrInput& input)
{
    input_ = sanitizedInput(input);
}

Px4CtbrInput Px4CtbrSixDofModel::input() const
{
    return input_;
}

void Px4CtbrSixDofModel::setWindNedMps(const Vec3& wind_ned_mps)
{
    wind_ned_mps_ = {finiteOr(wind_ned_mps.x, 0.0),
                     finiteOr(wind_ned_mps.y, 0.0),
                     0.0};
}

Vec3 Px4CtbrSixDofModel::windNedMps() const
{
    return wind_ned_mps_;
}

void Px4CtbrSixDofModel::setWindDriftNedMps(const Vec3& wind_drift_ned_mps)
{
    wind_drift_ned_mps_ = {finiteOr(wind_drift_ned_mps.x, 0.0),
                           finiteOr(wind_drift_ned_mps.y, 0.0),
                           0.0};
}

Vec3 Px4CtbrSixDofModel::windDriftNedMps() const
{
    return wind_drift_ned_mps_;
}

void Px4CtbrSixDofModel::setVelocityNedMps(const Vec3& velocity_ned_mps)
{
    state_.v_ned_mps = {finiteOr(velocity_ned_mps.x, 0.0),
                        finiteOr(velocity_ned_mps.y, 0.0),
                        finiteOr(velocity_ned_mps.z, 0.0)};
    computeAirData();
}

void Px4CtbrSixDofModel::integrate(double dt_s)
{
    integrate(dt_s, -1);
}

void Px4CtbrSixDofModel::integrate(double dt_s, int physics_substep_count_max_override)
{
    if (dt_s <= 0.0 || !std::isfinite(dt_s)) {
        return;
    }

    const double clamped_dt = std::min(dt_s, cfg_.max_runtime_dt);
    const int substeps = physicsSubstepCount(cfg_, clamped_dt, physics_substep_count_max_override);
    const double h = clamped_dt / static_cast<double>(substeps);
    for (int i = 0; i < substeps; ++i) {
        integrateSingleStep(h);
    }
    updateDerivedOutput();
}

void Px4CtbrSixDofModel::integrateFixedWingStallGlide(double dt_s,
                                                       double glide_speed_mps,
                                                       double sink_rate_mps)
{
    integrateFixedWingStallGlide(dt_s, glide_speed_mps, sink_rate_mps, -1);
}

void Px4CtbrSixDofModel::integrateFixedWingStallGlide(double dt_s,
                                                       double glide_speed_mps,
                                                       double sink_rate_mps,
                                                       int physics_substep_count_max_override)
{
    if (dt_s <= 0.0 || !std::isfinite(dt_s)) {
        return;
    }

    const Px4CtbrInput input = sanitizedInput(input_);
    const double clamped_dt = std::min(dt_s, cfg_.max_runtime_dt);
    const int substeps = physicsSubstepCount(cfg_, clamped_dt, physics_substep_count_max_override);
    const double h = clamped_dt / static_cast<double>(substeps);
    const double min_glide_speed = std::max(0.0, finiteOr(glide_speed_mps, 0.0));
    const double sink_rate = std::max(0.0, finiteOr(sink_rate_mps, 0.0));

    for (int i = 0; i < substeps; ++i) {
        const double body_roll_rate_radps = (cfg_.vehicle_type == VehicleType::FixedWing)
            ? -input.roll_rate_radps
            : input.roll_rate_radps;
        const Quat omega_body {0.0,
                               body_roll_rate_radps,
                               input.pitch_rate_radps,
                               input.yaw_rate_radps};
        const Quat q_dot = multiply(state_.q_nb, omega_body) * 0.5;
        state_.q_nb = normalize(state_.q_nb + q_dot * h);

        double roll_deg = 0.0;
        double pitch_deg = 0.0;
        double yaw_deg = 0.0;
        eulerFromQuatDeg(state_.q_nb, roll_deg, pitch_deg, yaw_deg);
        (void)roll_deg;
        (void)pitch_deg;
        const double yaw_rad = yaw_deg * kDegToRad;
        const double current_horizontal_speed = std::sqrt(state_.v_ned_mps.x * state_.v_ned_mps.x
                                                          + state_.v_ned_mps.y * state_.v_ned_mps.y);
        const double glide_speed = std::max(min_glide_speed, current_horizontal_speed);

        state_.v_ned_mps = {glide_speed * std::cos(yaw_rad),
                            glide_speed * std::sin(yaw_rad),
                            sink_rate};
        state_.p_ned_m += (state_.v_ned_mps + wind_drift_ned_mps_) * h;
    }

    updateDerivedOutput();
}

Px4CtbrState Px4CtbrSixDofModel::state() const
{
    return state_;
}

Px4CtbrAeroState Px4CtbrSixDofModel::aeroState() const
{
    return aero_;
}

CrashOutcome Px4CtbrSixDofModel::crashOutcome() const
{
    return crash_outcome_;
}

void Px4CtbrSixDofModel::clearCrashOutcome()
{
    crash_outcome_ = {};
}

CrashOutcome Px4CtbrSixDofModel::evaluateCrashContact(double ground_elevation_m,
                                                       double roll_deg,
                                                       double pitch_deg)
{
    CrashOutcome outcome;
    outcome.ground_elevation_m = finiteOr(ground_elevation_m, 0.0);
    outcome.ground_speed_mps = std::max(0.0, finiteOr(speedMps(), 0.0));
    outcome.vertical_speed_mps = std::max(0.0, finiteOr(verticalSpeedDownMps(), 0.0));
    outcome.horizontal_speed_mps = std::max(0.0, finiteOr(horizontalSpeedMps(), 0.0));
    outcome.impact_speed_mps = std::sqrt(outcome.horizontal_speed_mps * outcome.horizontal_speed_mps
                                         + outcome.vertical_speed_mps * outcome.vertical_speed_mps);
    outcome.roll_deg = finiteOr(roll_deg, 0.0);
    outcome.pitch_deg = finiteOr(pitch_deg, 0.0);
    outcome.impact_energy_j = 0.5 * cfg_.mass_kg
        * outcome.impact_speed_mps * outcome.impact_speed_mps;
    outcome.angular_rate_norm_radps = angularRateNormRadps();
    outcome.loss_control_mode = lossControlModeForEnvelopeState(aero_.envelope_state);

    const bool safe_tilt = std::fabs(outcome.roll_deg) <= cfg_.crash_safe_tilt_deg
        && std::fabs(outcome.pitch_deg) <= cfg_.crash_safe_tilt_deg;
    const bool rollover_tilt = std::fabs(outcome.roll_deg) > cfg_.rollover_tilt_deg
        || std::fabs(outcome.pitch_deg) > cfg_.rollover_tilt_deg;
    const bool destructive_tilt = std::fabs(outcome.roll_deg) > cfg_.impact_attitude_destroyed_tilt_deg
        || std::fabs(outcome.pitch_deg) > cfg_.impact_attitude_destroyed_tilt_deg;
    const bool vertical_impact = outcome.vertical_speed_mps > cfg_.safe_landing_down_speed_mps;
    const bool destructive_horizontal_impact = vertical_impact
        && outcome.horizontal_speed_mps >= cfg_.destroyed_horizontal_speed_mps;
    const bool destroyed_speed = outcome.impact_speed_mps >= cfg_.impact_destroyed_speed_mps
        || outcome.vertical_speed_mps >= cfg_.impact_vertical_destroyed_speed_mps
        || outcome.vertical_speed_mps >= cfg_.destroyed_down_speed_mps
        || destructive_horizontal_impact;
    const bool damaged_speed = outcome.impact_speed_mps >= cfg_.impact_damage_speed_mps;
    const bool hard_speed = outcome.impact_speed_mps >= cfg_.impact_hard_landing_speed_mps
        || outcome.vertical_speed_mps >= cfg_.hard_landing_down_speed_mps;
    const bool safe_speed = outcome.impact_speed_mps < cfg_.impact_hard_landing_speed_mps
        && outcome.vertical_speed_mps <= cfg_.safe_landing_down_speed_mps;

    if (destroyed_speed
        || destructive_tilt
        || aero_.envelope_state == FlightEnvelopeState::Spin) {
        outcome.severity = CrashSeverity::Destroyed;
    } else if (damaged_speed
               || rollover_tilt
               || aero_.envelope_state == FlightEnvelopeState::DeepStall) {
        outcome.severity = CrashSeverity::Damaged;
    } else if (!safe_speed || !safe_tilt || hard_speed) {
        outcome.severity = CrashSeverity::HardLanding;
    } else {
        outcome.severity = CrashSeverity::SafeLanding;
    }

    if (outcome.severity == CrashSeverity::SafeLanding) {
        outcome.cause = QStringLiteral("safe_landing");
    } else if (aero_.envelope_state == FlightEnvelopeState::Spin) {
        outcome.cause = QStringLiteral("spin_impact");
    } else if (aero_.envelope_state == FlightEnvelopeState::DeepStall) {
        outcome.cause = QStringLiteral("deep_stall_impact");
    } else if (aero_.envelope_state == FlightEnvelopeState::Stall) {
        outcome.cause = QStringLiteral("stall_impact");
    } else if (destructive_tilt || rollover_tilt) {
        outcome.cause = QStringLiteral("rollover");
    } else if (damaged_speed || destroyed_speed) {
        outcome.cause = QStringLiteral("impact_speed");
    } else {
        outcome.cause = QStringLiteral("hard_landing");
    }

    crash_outcome_ = outcome;
    if (outcome.severity != CrashSeverity::SafeLanding) {
        aero_.envelope_state = FlightEnvelopeState::Impact;
    }
    aero_.sink_rate_mps = outcome.vertical_speed_mps;
    return crash_outcome_;
}

Px4CtbrInput Px4CtbrSixDofModel::lastRequestedInput() const
{
    return last_requested_input_;
}

Px4CtbrInput Px4CtbrSixDofModel::lastEffectiveInput() const
{
    return last_effective_input_;
}

double Px4CtbrSixDofModel::speedMps() const
{
    return norm(state_.v_ned_mps + wind_drift_ned_mps_);
}

double Px4CtbrSixDofModel::verticalSpeedDownMps() const
{
    return std::max(0.0, finiteOr(state_.v_ned_mps.z, 0.0));
}

double Px4CtbrSixDofModel::horizontalSpeedMps() const
{
    const Vec3 ground_velocity_ned = state_.v_ned_mps + wind_drift_ned_mps_;
    return std::sqrt(ground_velocity_ned.x * ground_velocity_ned.x
                     + ground_velocity_ned.y * ground_velocity_ned.y);
}

double Px4CtbrSixDofModel::angularRateNormRadps() const
{
    return std::sqrt(last_effective_input_.roll_rate_radps * last_effective_input_.roll_rate_radps
                     + last_effective_input_.pitch_rate_radps * last_effective_input_.pitch_rate_radps
                     + last_effective_input_.yaw_rate_radps * last_effective_input_.yaw_rate_radps);
}

void Px4CtbrSixDofModel::stopMotion()
{
    state_.v_ned_mps = {};
}

void Px4CtbrSixDofModel::constrainToAltitudeFloor(double floor_hgt_m)
{
    if (!std::isfinite(floor_hgt_m) || state_.current_hgt_m > floor_hgt_m) {
        return;
    }

    state_.p_ned_m.z = state_.origin_hgt_m - floor_hgt_m;
    if (state_.v_ned_mps.z > 0.0) {
        state_.v_ned_mps.z = 0.0;
    }
    updateDerivedOutput();
}

void Px4CtbrSixDofModel::toOutput(double& lon,
                                  double& lat,
                                  double& hgt,
                                  int& ref,
                                  double& roll,
                                  double& pitch,
                                  double& azimuth) const
{
    lon = state_.current_lon_deg;
    lat = state_.current_lat_deg;
    hgt = state_.current_hgt_m;
    ref = state_.ref;
    double body_roll = 0.0;
    double body_pitch = 0.0;
    eulerFromQuatDeg(state_.q_nb, body_roll, body_pitch, azimuth);
    if (cfg_.vehicle_type == VehicleType::FixedWing) {
        body_roll = -body_roll;
    }

    roll = body_roll;
    pitch = body_pitch;
}

void Px4CtbrSixDofModel::applyOutputAttitudeJitter(double& roll, double& pitch, double& azimuth) const
{
    if (!cfg_.output_attitude_jitter_enabled
        || cfg_.output_attitude_jitter_frequency_hz <= 0.0
        || output_attitude_jitter_time_s_ <= 0.0) {
        return;
    }

    const double base_frequency_hz = cfg_.output_attitude_jitter_frequency_hz;
    roll += cfg_.output_attitude_jitter_roll_deg
        * outputAttitudeJitterWave(output_attitude_jitter_time_s_, base_frequency_hz);
    pitch += cfg_.output_attitude_jitter_pitch_deg
        * outputAttitudeJitterWave(output_attitude_jitter_time_s_, base_frequency_hz * 1.27);
    azimuth += cfg_.output_attitude_jitter_yaw_deg
        * outputAttitudeJitterWave(output_attitude_jitter_time_s_, base_frequency_hz * 0.73);
}

void Px4CtbrSixDofModel::integrateSingleStep(double dt_s)
{
    const Px4CtbrInput requested = sanitizedInput(input_);
    last_requested_input_ = requested;

    computeAirData();
    updateEnvelopeState(dt_s, requested);
    updateControlAuthority();
    const Px4CtbrInput input = effectiveInput(requested);
    last_effective_input_ = input;

    const double body_roll_rate_radps = (cfg_.vehicle_type == VehicleType::FixedWing)
        ? -input.roll_rate_radps
        : input.roll_rate_radps;
    const Quat omega_body {0.0, body_roll_rate_radps, input.pitch_rate_radps, input.yaw_rate_radps};
    const Quat q_dot = multiply(state_.q_nb, omega_body) * 0.5;
    state_.q_nb = normalize(state_.q_nb + q_dot * dt_s);

    computeAirData();

    const bool is_fixed_wing = cfg_.vehicle_type == VehicleType::FixedWing;
    const double envelope_loss_intensity = is_fixed_wing && cfg_.fixed_wing_aero_enabled
        ? fixedWingEnvelopeLossIntensity(cfg_, aero_)
        : 0.0;
    const double thrust_n = input.thrust_norm * cfg_.max_thrust_n;
    Vec3 force_body;
    if (cfg_.vehicle_type == VehicleType::Multicopter) {
        force_body = {0.0, 0.0, -thrust_n};
    } else {
        force_body = {thrust_n, 0.0, 0.0};
    }

    const bool can_generate_lift = is_fixed_wing
        && cfg_.fixed_wing_lift_enabled
        && cfg_.fixed_wing_aero_enabled
        && aero_.forward_speed_mps > cfg_.fixed_wing_min_lift_speed_mps
        && cfg_.wing_area_m2 > 0.0;

    if (can_generate_lift) {
        double lift_n = aero_.qbar * cfg_.wing_area_m2 * aero_.cl;
        if (lift_n > 0.0 && envelope_loss_intensity > 0.0) {
            lift_n *= 1.0 - 0.85 * envelope_loss_intensity;
        }
        force_body.z -= lift_n;
    }

    Quat thrust_q_nb = state_.q_nb;
    if (cfg_.vehicle_type == VehicleType::Multicopter) {
        double thrust_roll = 0.0;
        double thrust_pitch = 0.0;
        double thrust_yaw = 0.0;
        eulerFromQuatDeg(state_.q_nb, thrust_roll, thrust_pitch, thrust_yaw);
        thrust_q_nb = quatFromEulerDeg(-thrust_roll, thrust_pitch, thrust_yaw);
    }
    const Vec3 force_thrust_ned = rotateBodyToNed(thrust_q_nb, force_body);
    const Vec3 force_gravity_ned {0.0, 0.0, cfg_.mass_kg * cfg_.gravity_mps2};

    const Vec3 air_velocity_ned = state_.v_ned_mps - wind_ned_mps_;
    const double air_speed = norm(air_velocity_ned);
    Vec3 force_drag_ned = -(air_velocity_ned * cfg_.linear_drag_n_per_mps
                            + air_velocity_ned * (cfg_.quadratic_drag_n_per_mps2 * air_speed));

    if (is_fixed_wing && cfg_.wing_area_m2 > 0.0) {
        const double aero_qbar = aero_.qbar;
        if (aero_qbar > 0.0) {
            double drag_force = aero_qbar * cfg_.wing_area_m2 * aero_.cd;
            const double loss_drag_factor = lossControlDragFactor(cfg_, aero_.envelope_state);
            if (loss_drag_factor > 0.0) {
                drag_force *= loss_drag_factor;
            }
            const double air_speed_body = norm(aero_.air_velocity_body);
            if (air_speed_body > kMinAirspeedForAngles) {
                const Vec3 air_dir_body = aero_.air_velocity_body / air_speed_body;
                force_drag_ned += rotateBodyToNed(state_.q_nb, -(air_dir_body * drag_force));
            }
        }

        const bool stalled = aero_.envelope_state == FlightEnvelopeState::Stall
            || aero_.envelope_state == FlightEnvelopeState::DeepStall
            || aero_.envelope_state == FlightEnvelopeState::Spin;
        if (stalled) {
            const double spd_body = norm(aero_.air_velocity_body);
            const double stall_drag_scale = std::max(
                cfg_.loss_control_dynamic_speed_enabled
                    ? lossControlDragFactor(cfg_, aero_.envelope_state)
                    : 1.0,
                cfg_.loss_control_dynamic_speed_enabled ? cfg_.loss_control_min_drag_factor : 1.0);
            const Vec3 stall_drag_body = -(aero_.air_velocity_body
                * (cfg_.fixed_wing_stall_drag_linear_n_per_mps * stall_drag_scale)
                + aero_.air_velocity_body
                * (cfg_.fixed_wing_stall_drag_quadratic_n_per_mps2 * stall_drag_scale * spd_body));
            force_drag_ned += rotateBodyToNed(state_.q_nb, stall_drag_body);
        }
    }

    Vec3 force_ned = force_thrust_ned + force_gravity_ned + force_drag_ned;
    if (is_fixed_wing && envelope_loss_intensity > 0.0) {
        const double gravity_factor = cfg_.loss_control_dynamic_speed_enabled
            ? cfg_.loss_control_gravity_factor
            : 1.0;
        force_ned.z += cfg_.mass_kg * cfg_.gravity_mps2 * 0.75 * gravity_factor * envelope_loss_intensity;
    }
    if (is_fixed_wing && cfg_.loss_control_dynamic_speed_enabled) {
        double descent_min_mps = 0.0;
        double descent_max_mps = 0.0;
        bool descent_range_valid =
            lossControlDescentSpeedRange(cfg_, aero_.envelope_state, descent_min_mps, descent_max_mps);
        if (!descent_range_valid && envelope_loss_intensity >= 0.75) {
            descent_min_mps = cfg_.loss_control_stall_descent_speed_min_mps;
            descent_max_mps = cfg_.loss_control_stall_descent_speed_max_mps;
            descent_range_valid = true;
        }
        if (descent_range_valid) {
            double roll_deg = 0.0;
            double pitch_deg = 0.0;
            double yaw_deg = 0.0;
            eulerFromQuatDeg(state_.q_nb, roll_deg, pitch_deg, yaw_deg);
            (void)roll_deg;
            (void)yaw_deg;

            const double nose_down_intensity = smoothstep(20.0,
                                                          70.0,
                                                          std::max(0.0, -pitch_deg));
            const double rate_intensity = smoothstep(0.6, 3.5, angularRateNormRadps());
            double state_intensity = std::max(envelope_loss_intensity,
                                              std::max(nose_down_intensity,
                                                       rate_intensity * 0.7));
            switch (aero_.envelope_state) {
            case FlightEnvelopeState::Stall:
                state_intensity = std::max(state_intensity, 0.65);
                break;
            case FlightEnvelopeState::DeepStall:
                state_intensity = std::max(state_intensity, 0.75);
                break;
            case FlightEnvelopeState::Spin:
                state_intensity = std::max(state_intensity, 0.85);
                break;
            default:
                if (envelope_loss_intensity >= 0.75) {
                    state_intensity = std::max(state_intensity, 0.55);
                }
                break;
            }
            state_intensity = clamp(state_intensity, 0.0, 1.0);
            double target_descent_mps = descent_min_mps
                + (descent_max_mps - descent_min_mps) * state_intensity;
            if (nose_down_intensity > 0.5) {
                target_descent_mps = std::max(
                    target_descent_mps,
                    cfg_.loss_control_severe_dive_descent_speed_min_mps);
            }

            const double current_down_speed_mps = std::max(0.0, finiteOr(state_.v_ned_mps.z, 0.0));
            if (current_down_speed_mps < target_descent_mps) {
                const double descent_accel_mps2 = clamp(
                    (target_descent_mps - current_down_speed_mps) * cfg_.loss_control_descent_response,
                    0.0,
                    cfg_.gravity_mps2 * 6.0);
                force_ned.z += cfg_.mass_kg * descent_accel_mps2;
            } else if (current_down_speed_mps > descent_max_mps && nose_down_intensity < 0.5) {
                const double excess_down_speed_mps = current_down_speed_mps - descent_max_mps;
                const double damping_accel_mps2 = clamp(
                    excess_down_speed_mps * cfg_.loss_control_descent_overspeed_damping,
                    0.0,
                    cfg_.gravity_mps2);
                force_ned.z -= cfg_.mass_kg * damping_accel_mps2;
            }
        }
    }
    const Vec3 acceleration_ned = force_ned / cfg_.mass_kg;

    state_.v_ned_mps += acceleration_ned * dt_s;
    if (is_fixed_wing) {
        const Vec3 next_air_velocity_ned = state_.v_ned_mps - wind_ned_mps_;
        const double next_air_speed = norm(next_air_velocity_ned);
        const double airspeed_limit = std::max(kMinFixedWingAirspeedLimitMps,
                                               cfg_.destroyed_horizontal_speed_mps * 3.0);
        if (next_air_speed > airspeed_limit) {
            state_.v_ned_mps = wind_ned_mps_ + next_air_velocity_ned * (airspeed_limit / next_air_speed);
        }
    }
    state_.p_ned_m += (state_.v_ned_mps + wind_drift_ned_mps_) * dt_s;
    computeAirData();
    updateControlAuthority();
}

void Px4CtbrSixDofModel::computeAirData()
{
    const FlightEnvelopeState envelope_state = aero_.envelope_state;
    const double control_authority = aero_.control_authority;

    aero_ = {};
    aero_.envelope_state = envelope_state;
    aero_.control_authority = control_authority;
    aero_.air_velocity_ned = state_.v_ned_mps - wind_ned_mps_;
    aero_.sink_rate_mps = std::max(0.0, finiteOr(state_.v_ned_mps.z, 0.0));

    if (cfg_.vehicle_type != VehicleType::FixedWing || !cfg_.fixed_wing_aero_enabled) {
        aero_.airspeed_mps = norm(aero_.air_velocity_ned);
        aero_.forward_speed_mps = aero_.airspeed_mps;
        aero_.qbar = 0.5 * cfg_.air_density_kgpm3 * aero_.airspeed_mps * aero_.airspeed_mps;
        aero_.stall_margin = 1.0;
        aero_.control_authority = 1.0;
        return;
    }

    aero_.air_velocity_body = rotateNedToBody(state_.q_nb, aero_.air_velocity_ned);
    aero_.airspeed_mps = norm(aero_.air_velocity_body);
    aero_.forward_speed_mps = std::max(0.0, aero_.air_velocity_body.x);
    const double forward_for_alpha = std::max(kMinAirspeedForAngles, aero_.air_velocity_body.x);
    aero_.alpha_rad = std::atan2(aero_.air_velocity_body.z, forward_for_alpha)
        - cfg_.fixed_wing_zero_lift_aoa_deg * kDegToRad;
    if (aero_.airspeed_mps > kMinAirspeedForAngles) {
        aero_.beta_rad = std::asin(clamp(aero_.air_velocity_body.y / aero_.airspeed_mps, -1.0, 1.0));
    }
    aero_.qbar = 0.5 * cfg_.air_density_kgpm3 * aero_.airspeed_mps * aero_.airspeed_mps;
    aero_.cl = liftCoefficient(aero_.alpha_rad);
    aero_.cd = dragCoefficient(aero_.alpha_rad, aero_.beta_rad);
    aero_.cm = pitchMomentCoefficient(aero_.alpha_rad);

    const double alpha_crit_rad = std::max(1.0 * kDegToRad, cfg_.alpha_crit_deg * kDegToRad);
    const double alpha_margin = (alpha_crit_rad - std::fabs(aero_.alpha_rad)) / alpha_crit_rad;
    const double beta_spin_rad = std::max(1.0 * kDegToRad, cfg_.beta_spin_deg * kDegToRad);
    const double beta_margin = (beta_spin_rad - std::fabs(aero_.beta_rad)) / beta_spin_rad;
    const double min_qbar = std::max(1e-6, qbarMin());
    const double qbar_margin = (aero_.qbar - min_qbar) / min_qbar;
    const double min_airspeed = std::max(kMinAirspeedForAngles, cfg_.fixed_wing_min_lift_speed_mps);
    const double airspeed_margin = (aero_.airspeed_mps - min_airspeed) / min_airspeed;

    const double weight_n = std::max(kMinMassKg, cfg_.mass_kg) * std::max(0.1, cfg_.gravity_mps2);
    const double aero_load_factor = (cfg_.wing_area_m2 > 0.0)
        ? std::fabs(aero_.qbar * cfg_.wing_area_m2 * aero_.cl) / weight_n
        : 1.0;

    double roll_deg = 0.0;
    double pitch_deg = 0.0;
    double yaw_deg = 0.0;
    eulerFromQuatDeg(state_.q_nb, roll_deg, pitch_deg, yaw_deg);
    (void)yaw_deg;
    const double bank_rad = std::min(std::fabs(roll_deg) * kDegToRad, 80.0 * kDegToRad);
    const double bank_load_factor = 1.0 / std::max(0.17, std::cos(bank_rad));
    aero_.load_factor = std::max(1.0, std::max(aero_load_factor, bank_load_factor));

    const double load_margin_reference = std::max(1.1, cfg_.load_stall_margin_g);
    const double load_margin = (load_margin_reference - aero_.load_factor) / (load_margin_reference - 1.0);
    aero_.stall_margin = std::min(std::min(alpha_margin, beta_margin),
                                  std::min(std::min(qbar_margin, airspeed_margin), load_margin));
    aero_.envelope_risk = fixedWingEnvelopeRisk(cfg_, aero_, roll_deg, pitch_deg);
}

void Px4CtbrSixDofModel::updateEnvelopeState(double dt_s, const Px4CtbrInput& requested_input)
{
    if (cfg_.vehicle_type != VehicleType::FixedWing || !cfg_.fixed_wing_aero_enabled) {
        aero_.envelope_state = FlightEnvelopeState::Normal;
        envelope_timers_ = {};
        return;
    }

    const double dt = std::max(0.0, finiteOr(dt_s, 0.0));
    const double abs_alpha = std::fabs(aero_.alpha_rad);
    const double abs_beta = std::fabs(aero_.beta_rad);
    const double alpha_pre = cfg_.alpha_pre_stall_deg * kDegToRad;
    const double alpha_crit = cfg_.alpha_crit_deg * kDegToRad;
    const double alpha_recover = cfg_.alpha_recover_deg * kDegToRad;
    const double beta_spin = cfg_.beta_spin_deg * kDegToRad;
    const double beta_pre = beta_spin * 0.55;
    const double min_qbar = qbarMin();
    const double min_recovery_qbar = min_qbar * 1.2;

    double roll_deg = 0.0;
    double pitch_deg = 0.0;
    double yaw_deg = 0.0;
    eulerFromQuatDeg(state_.q_nb, roll_deg, pitch_deg, yaw_deg);
    (void)yaw_deg;

    const bool qbar_low = aero_.qbar < min_qbar;
    const bool load_pre_stall = aero_.load_factor >= cfg_.load_pre_stall_g || aero_.stall_margin <= 0.35;
    const bool load_stall = aero_.load_factor >= cfg_.load_stall_g || aero_.stall_margin <= 0.05;
    const bool attitude_pre_stall = std::max(0.0, pitch_deg) >= cfg_.pitch_pre_stall_deg
        || std::fabs(roll_deg) >= cfg_.bank_pre_stall_deg;
    const bool attitude_stall = std::max(0.0, pitch_deg) >= cfg_.pitch_stall_deg
        || std::fabs(roll_deg) >= cfg_.bank_stall_deg;
    const bool envelope_risk_pre_stall = aero_.envelope_risk >= cfg_.envelope_risk_pre_stall;
    const bool envelope_risk_stall = aero_.envelope_risk >= cfg_.envelope_risk_stall;
    const double pitch_recover_deg = std::max(0.0, cfg_.pitch_pre_stall_deg - 3.0);
    const double bank_recover_deg = std::max(0.0, cfg_.bank_pre_stall_deg - 3.0);
    const bool attitude_recovered = std::max(0.0, pitch_deg) <= pitch_recover_deg
        && std::fabs(roll_deg) <= bank_recover_deg;
    const bool envelope_risk_recovered = aero_.envelope_risk <= cfg_.envelope_risk_pre_stall * 0.65;
    const bool beta_pre_stall = abs_beta >= beta_pre;
    const bool beta_stall = abs_beta >= beta_spin
        && (abs_alpha >= alpha_pre * 0.55 || qbar_low || aero_.stall_margin <= 0.25);
    const bool strong_pitch = std::fabs(requested_input.pitch_rate_radps) > cfg_.max_pitch_rate_radps * 0.45;
    const bool strong_roll = std::fabs(requested_input.roll_rate_radps) > cfg_.max_roll_rate_radps * 0.45;
    const bool strong_yaw = std::fabs(requested_input.yaw_rate_radps) > cfg_.max_yaw_rate_radps * 0.45;
    const int strong_axis_count = static_cast<int>(strong_pitch)
        + static_cast<int>(strong_roll)
        + static_cast<int>(strong_yaw);
    const bool coupled_overcontrol = strong_axis_count >= 2
        && (aero_.stall_margin <= 0.45 || abs_alpha >= alpha_pre * 0.7 || abs_beta >= beta_pre);
    const bool pre_stall = abs_alpha >= alpha_pre
        || qbar_low
        || beta_pre_stall
        || load_pre_stall
        || attitude_pre_stall
        || envelope_risk_pre_stall
        || coupled_overcontrol;
    const bool stall = abs_alpha >= alpha_crit
        || qbar_low
        || load_stall
        || attitude_stall
        || envelope_risk_stall
        || beta_stall
        || (coupled_overcontrol && aero_.stall_margin <= 0.18);
    const bool recovery = abs_alpha <= alpha_recover
        && abs_beta < beta_pre
        && aero_.qbar >= min_recovery_qbar
        && aero_.airspeed_mps >= cfg_.fixed_wing_min_lift_speed_mps
        && aero_.load_factor < cfg_.load_recover_g;
    const bool pre_stall_recovered = recovery
        && !pre_stall
        && attitude_recovered
        && envelope_risk_recovered;
    const bool pre_stall_degraded = pre_stall
        || aero_.sink_rate_mps >= cfg_.hard_landing_down_speed_mps
        || aero_.control_authority <= 0.70;
    const bool persistent_pre_stall_loss = pre_stall_degraded
        && !pre_stall_recovered
        && (aero_.stall_margin <= 0.20
            || aero_.airspeed_mps <= cfg_.fixed_wing_min_lift_speed_mps * 1.5
            || aero_.sink_rate_mps >= cfg_.hard_landing_down_speed_mps
            || std::max(0.0, pitch_deg) >= cfg_.pitch_pre_stall_deg + 10.0
            || std::fabs(roll_deg) >= cfg_.bank_pre_stall_deg + 8.0
            || aero_.envelope_risk >= (cfg_.envelope_risk_pre_stall + cfg_.envelope_risk_stall) * 0.5);
    const bool deep_stall = stall
        && (aero_.airspeed_mps < cfg_.fixed_wing_min_lift_speed_mps * 1.25
            || abs_alpha >= alpha_crit * 1.55
            || std::max(0.0, pitch_deg) >= cfg_.pitch_stall_deg)
        && aero_.sink_rate_mps > cfg_.safe_landing_down_speed_mps
        && (std::fabs(pitch_deg) > cfg_.alpha_pre_stall_deg || strong_pitch);
    const bool strong_roll_or_yaw = strong_roll || strong_yaw;
    const bool spin = (abs_beta >= beta_spin
                       && (abs_alpha >= alpha_pre * 0.55 || qbar_low || aero_.stall_margin <= 0.25))
        || (strong_roll_or_yaw && (abs_alpha >= alpha_crit * 0.8 || aero_.stall_margin <= 0.18))
        || (strong_axis_count >= 3 && aero_.stall_margin <= 0.35);

    const auto transition_to = [this](FlightEnvelopeState next_state) {
        if (aero_.envelope_state != next_state) {
            aero_.envelope_state = next_state;
            envelope_timers_ = {};
        }
    };

    switch (aero_.envelope_state) {
    case FlightEnvelopeState::Normal:
        if (pre_stall) {
            envelope_timers_.pre_stall_s += dt;
            if (envelope_timers_.pre_stall_s >= cfg_.pre_stall_dwell_s) {
                transition_to(FlightEnvelopeState::PreStall);
            }
        } else {
            envelope_timers_ = {};
        }
        break;
    case FlightEnvelopeState::PreStall:
        if (stall) {
            envelope_timers_.stall_s += dt;
            if (envelope_timers_.stall_s >= cfg_.stall_dwell_s) {
                transition_to(FlightEnvelopeState::Stall);
            }
        } else if (pre_stall_recovered) {
            envelope_timers_.recovery_s += dt;
            if (envelope_timers_.recovery_s >= cfg_.recovery_dwell_s) {
                transition_to(FlightEnvelopeState::Normal);
            }
        } else if (persistent_pre_stall_loss) {
            envelope_timers_.stall_s += dt;
            if (envelope_timers_.stall_s >= std::max(cfg_.stall_dwell_s, 1.5)) {
                transition_to(FlightEnvelopeState::Stall);
            }
        } else {
            envelope_timers_.stall_s = 0.0;
            envelope_timers_.recovery_s = 0.0;
        }
        break;
    case FlightEnvelopeState::Stall:
        if (spin) {
            envelope_timers_.spin_s += dt;
            if (envelope_timers_.spin_s >= cfg_.spin_dwell_s) {
                transition_to(FlightEnvelopeState::Spin);
            }
        } else {
            envelope_timers_.spin_s = 0.0;
        }
        if (aero_.envelope_state == FlightEnvelopeState::Stall && deep_stall) {
            envelope_timers_.deep_stall_s += dt;
            if (envelope_timers_.deep_stall_s >= cfg_.deep_stall_dwell_s) {
                transition_to(FlightEnvelopeState::DeepStall);
            }
        } else {
            envelope_timers_.deep_stall_s = 0.0;
        }
        if (aero_.envelope_state == FlightEnvelopeState::Stall && recovery) {
            transition_to(FlightEnvelopeState::Recovery);
        }
        break;
    case FlightEnvelopeState::DeepStall:
    case FlightEnvelopeState::Spin:
        if (recovery) {
            envelope_timers_.recovery_s += dt;
            if (envelope_timers_.recovery_s >= cfg_.recovery_dwell_s) {
                transition_to(FlightEnvelopeState::Recovery);
            }
        } else {
            envelope_timers_.recovery_s = 0.0;
        }
        break;
    case FlightEnvelopeState::Recovery:
        if (stall) {
            transition_to(FlightEnvelopeState::Stall);
        } else if (recovery) {
            envelope_timers_.recovery_s += dt;
            if (envelope_timers_.recovery_s >= cfg_.recovery_dwell_s) {
                transition_to(FlightEnvelopeState::Normal);
            }
        } else if (pre_stall) {
            transition_to(FlightEnvelopeState::PreStall);
        }
        break;
    case FlightEnvelopeState::Impact:
    default:
        break;
    }
}

void Px4CtbrSixDofModel::updateControlAuthority()
{
    if (cfg_.vehicle_type != VehicleType::FixedWing || !cfg_.fixed_wing_aero_enabled) {
        aero_.control_authority = 1.0;
        return;
    }

    const double alpha_pre = cfg_.alpha_pre_stall_deg * kDegToRad;
    const double alpha_deep = std::max(cfg_.alpha_crit_deg * kDegToRad * 1.7,
                                       (cfg_.alpha_crit_deg + 10.0) * kDegToRad);
    const double qbar_factor = smoothstep(qbarMin(), qbarNominal(), aero_.qbar);
    const double alpha_factor = 1.0 - smoothstep(alpha_pre, alpha_deep, std::fabs(aero_.alpha_rad));
    const double beta_spin = std::max(1.0 * kDegToRad, cfg_.beta_spin_deg * kDegToRad);
    const double beta_factor = 1.0 - smoothstep(beta_spin * 0.55,
                                                beta_spin * 1.35,
                                                std::fabs(aero_.beta_rad));
    const double load_factor = 1.0 - smoothstep(1.7, 4.0, aero_.load_factor);
    const double state_factor = envelopeStateFactor(aero_.envelope_state);
    const double risk_factor = 1.0 - 0.75 * smoothstep(cfg_.envelope_risk_pre_stall,
                                                        cfg_.envelope_risk_stall,
                                                        aero_.envelope_risk);
    const double envelope_factor = aero_.envelope_state == FlightEnvelopeState::Normal
        ? 1.0
        : std::min(risk_factor, std::min(alpha_factor, std::min(beta_factor, load_factor)));
    const double authority_floor = aero_.envelope_state == FlightEnvelopeState::Normal
        ? std::max(cfg_.control_authority_min, 0.65)
        : cfg_.control_authority_min;
    aero_.control_authority = clamp(qbar_factor * envelope_factor * state_factor,
                                    authority_floor,
                                    1.0);
    if (aero_.envelope_state == FlightEnvelopeState::Impact) {
        aero_.control_authority = 0.0;
    }
}

Px4CtbrInput Px4CtbrSixDofModel::effectiveInput(const Px4CtbrInput& requested_input) const
{
    Px4CtbrInput effective = requested_input;
    if (cfg_.vehicle_type != VehicleType::FixedWing || !cfg_.fixed_wing_aero_enabled) {
        return effective;
    }

    effective.roll_rate_radps *= aero_.control_authority;
    effective.pitch_rate_radps *= aero_.control_authority;
    effective.yaw_rate_radps *= aero_.control_authority;

    const double sign = deterministicDisturbanceSign();
    const double loss_intensity = fixedWingEnvelopeLossIntensity(cfg_, aero_);
    const double nose_down_rate = pitchMomentCoefficient(aero_.alpha_rad)
        * cfg_.max_pitch_rate_radps * 0.45;
    effective.thrust_norm *= 1.0 - 0.70 * loss_intensity;

    switch (aero_.envelope_state) {
    case FlightEnvelopeState::PreStall:
        effective.roll_rate_radps += sign * cfg_.max_roll_rate_radps * 0.03 * loss_intensity;
        effective.pitch_rate_radps += nose_down_rate * 0.25
            - cfg_.max_pitch_rate_radps * 0.03 * loss_intensity;
        break;
    case FlightEnvelopeState::Stall:
        effective.roll_rate_radps += sign * cfg_.max_roll_rate_radps * 0.14 * std::max(0.35, loss_intensity);
        effective.pitch_rate_radps += nose_down_rate
            - cfg_.max_pitch_rate_radps * 0.10 * std::max(0.25, loss_intensity);
        effective.yaw_rate_radps += sign * cfg_.max_yaw_rate_radps * 0.05 * loss_intensity;
        break;
    case FlightEnvelopeState::DeepStall:
        effective.roll_rate_radps += sign * cfg_.max_roll_rate_radps * 0.20;
        effective.pitch_rate_radps += nose_down_rate * 0.35
            - cfg_.max_pitch_rate_radps * 0.12;
        effective.yaw_rate_radps += sign * cfg_.max_yaw_rate_radps * 0.08;
        break;
    case FlightEnvelopeState::Spin:
        effective.roll_rate_radps += sign * cfg_.max_roll_rate_radps * 0.32;
        effective.pitch_rate_radps += nose_down_rate * 0.20
            - cfg_.max_pitch_rate_radps * 0.08;
        effective.yaw_rate_radps += sign * cfg_.max_yaw_rate_radps * 0.42;
        break;
    case FlightEnvelopeState::Recovery:
        effective.pitch_rate_radps += nose_down_rate * 0.20
            - cfg_.max_pitch_rate_radps * 0.02 * loss_intensity;
        break;
    default:
        break;
    }

    effective.roll_rate_radps = clamp(effective.roll_rate_radps,
                                      -cfg_.max_roll_rate_radps,
                                      cfg_.max_roll_rate_radps);
    effective.pitch_rate_radps = clamp(effective.pitch_rate_radps,
                                       -cfg_.max_pitch_rate_radps,
                                       cfg_.max_pitch_rate_radps);
    effective.yaw_rate_radps = clamp(effective.yaw_rate_radps,
                                     -cfg_.max_yaw_rate_radps,
                                     cfg_.max_yaw_rate_radps);
    return effective;
}

double Px4CtbrSixDofModel::liftCoefficient(double alpha_rad) const
{
    const double alpha_crit = std::max(1.0 * kDegToRad, cfg_.alpha_crit_deg * kDegToRad);
    const double abs_alpha = std::fabs(alpha_rad);
    const double sign = alpha_rad >= 0.0 ? 1.0 : -1.0;
    double cl = 0.0;
    if (abs_alpha <= alpha_crit) {
        cl = cfg_.cl_alpha * alpha_rad;
    } else {
        const double cl_peak = clamp(cfg_.cl_alpha * alpha_crit, 0.0, cfg_.cl_max);
        const double alpha_deep = std::max(alpha_crit * 2.4, alpha_crit + 25.0 * kDegToRad);
        const double deep_blend = smoothstep(alpha_crit, alpha_deep, abs_alpha);
        const double overshoot = abs_alpha - alpha_crit;
        const double dropped = cl_peak - cfg_.fixed_wing_post_stall_cl_drop_rate * overshoot;
        const double residual_cl = cfg_.cl_deep_stall * (1.0 - 0.85 * deep_blend);
        cl = sign * std::max(residual_cl, dropped);
    }
    return clamp(cl, cfg_.fixed_wing_min_lift_coefficient, cfg_.cl_max);
}

double Px4CtbrSixDofModel::dragCoefficient(double alpha_rad, double beta_rad) const
{
    const double abs_alpha = std::fabs(alpha_rad);
    const double alpha_crit = std::max(1.0 * kDegToRad, cfg_.alpha_crit_deg * kDegToRad);
    const double alpha_deep = std::max(alpha_crit * 1.7, alpha_crit + 10.0 * kDegToRad);
    double cd = cfg_.cd0
        + cfg_.cd_alpha2 * alpha_rad * alpha_rad
        + cfg_.fixed_wing_induced_drag_factor * aero_.cl * aero_.cl
        + 0.10 * beta_rad * beta_rad;
    double stall_blend = smoothstep(alpha_crit, alpha_deep, abs_alpha);
    if (aero_.envelope_state == FlightEnvelopeState::Stall
        || aero_.envelope_state == FlightEnvelopeState::DeepStall
        || aero_.envelope_state == FlightEnvelopeState::Spin) {
        stall_blend = std::max(0.55, stall_blend);
    }
    cd += cfg_.cd_stall * stall_blend;
    cd += cfg_.fixed_wing_body_drag_coefficient;
    return std::max(0.0, cd);
}

double Px4CtbrSixDofModel::pitchMomentCoefficient(double alpha_rad) const
{
    const double alpha_pre = cfg_.alpha_pre_stall_deg * kDegToRad;
    const double alpha_deep = std::max(cfg_.alpha_crit_deg * kDegToRad * 1.7,
                                       (cfg_.alpha_crit_deg + 10.0) * kDegToRad);
    const double blend = smoothstep(alpha_pre, alpha_deep, std::fabs(alpha_rad));
    if (blend <= 0.0) {
        return 0.0;
    }
    const double sign = alpha_rad >= 0.0 ? -1.0 : 1.0;
    double cm = sign * std::fabs(cfg_.cm_stall_nose_down) * blend;
    if (aero_.envelope_state == FlightEnvelopeState::DeepStall) {
        cm *= 0.35;
    }
    return cm;
}

double Px4CtbrSixDofModel::deterministicDisturbanceSign() const
{
    const double seed = static_cast<double>(cfg_.deterministic_disturbance_seed)
        + state_.origin_lon_deg * 13.0
        + state_.origin_lat_deg * 17.0
        + state_.origin_hgt_m * 0.019;
    return std::sin(seed) >= 0.0 ? 1.0 : -1.0;
}

double Px4CtbrSixDofModel::qbarMin() const
{
    return qbarMinForConfig(cfg_);
}

double Px4CtbrSixDofModel::qbarNominal() const
{
    return qbarNominalForConfig(cfg_);
}

Px4CtbrInput Px4CtbrSixDofModel::sanitizedInput(const Px4CtbrInput& input) const
{
    Px4CtbrInput result;
    result.thrust_norm = finiteOr(input.thrust_norm, 0.0);
    result.roll_rate_radps = finiteOr(input.roll_rate_radps, 0.0);
    result.pitch_rate_radps = finiteOr(input.pitch_rate_radps, 0.0);
    result.yaw_rate_radps = finiteOr(input.yaw_rate_radps, 0.0);

    if (cfg_.clamp_input) {
        result.thrust_norm = clamp(result.thrust_norm, 0.0, 1.0);
        result.roll_rate_radps = clamp(result.roll_rate_radps,
                                       -cfg_.max_roll_rate_radps,
                                       cfg_.max_roll_rate_radps);
        result.pitch_rate_radps = clamp(result.pitch_rate_radps,
                                        -cfg_.max_pitch_rate_radps,
                                        cfg_.max_pitch_rate_radps);
        result.yaw_rate_radps = clamp(result.yaw_rate_radps,
                                      -cfg_.max_yaw_rate_radps,
                                      cfg_.max_yaw_rate_radps);
    }

    return result;
}

void Px4CtbrSixDofModel::advanceOutputAttitudeJitter(double dt_s)
{
    if (dt_s <= 0.0 || !std::isfinite(dt_s)) {
        return;
    }

    output_attitude_jitter_time_s_ += dt_s;
    if (output_attitude_jitter_time_s_ > kOutputJitterTimeWrapS) {
        output_attitude_jitter_time_s_ = std::fmod(output_attitude_jitter_time_s_,
                                                   kOutputJitterTimeWrapS);
    }
}

void Px4CtbrSixDofModel::updateDerivedOutput()
{
    iagnt::InstagentUtilities::xy2lonlat(state_.p_ned_m.x,
                                         state_.p_ned_m.y,
                                         state_.origin_lon_deg,
                                         state_.origin_lat_deg,
                                         state_.current_lon_deg,
                                         state_.current_lat_deg);
    state_.current_hgt_m = state_.origin_hgt_m - state_.p_ned_m.z;
}
