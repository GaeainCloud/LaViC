#ifndef IAGNT_DYNAMICS_PX4_CTBR_H
#define IAGNT_DYNAMICS_PX4_CTBR_H

#include "DynamicsInterface.h"
#include "DynamicsPlugins.h"
#include "Px4CtbrSixDofModel.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QString>

#include <initializer_list>
#include <memory>
#include <vector>

namespace iagnt {
class Instagent;
}

class EnvServiceClient;
class QThread;

class iagnt_dynamics_px4_ctbr
    : public iagnt::DynamicsBase
    , public iagnt::DynamicsInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_dynamics_px4_ctbr.json")
#endif
    Q_INTERFACES(iagnt::DynamicsInterface)

public:
    enum WorkingMode
    {
        Takeoff = 0,
        Land = 1,
        HoverHold = 2,
        LevelFlight = 20,
        AttitudeHold = 30,
        ManualPx4Ctbr = 60,
        WindLossOfControl = 998,
        Idle = 999
    };

    explicit iagnt_dynamics_px4_ctbr(QObject* parent = nullptr);
    ~iagnt_dynamics_px4_ctbr() override;

    iagnt::DynamicsBase* create_plugin(QObject* parent = nullptr) override;
    void bind_agent(iagnt::Instagent* agent) override;
    void initialize(const QJsonObject& initjo) override;
    void finalize() override;

    QJsonObject build_runtime_last_tangent_waypoints() override;
    void update_runtime_major_waypoints(const QJsonObject& wpkjo) override;
    void prepare(QStringList& errors) override;
    void prestep(const double predicted_dist, quint32 nstp) override;

    void step(double& lon,
              double& lat,
              double& hgt,
              int& ref,
              double& roll,
              double& pitch,
              double& azimuth) override;

    void position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref) override;

    void attitude(double& roll,
                  double& pitch,
                  double& azimuth) override;

    void prev_position(double& lon,
                       double& lat,
                       double& hgt,
                       int& ref) override;

    void prev_attitude(double& roll,
                       double& pitch,
                       double& azimuth) override;

    void quit() override;
    iagnt::AgentDynamicsWorkingStatus working_status() override;

    QList<int> get_modes() const override;
    bool prepare_mode(int mode, QJsonObject pjo) override;
    bool shift_mode(int mode) override;
    bool check_mode(int mode, QJsonObject pjo) override;
    QList<int> get_mode_details(QJsonArray& mode_details) const override;
    int get_current_mode() override;

private:
    struct ControlSettings
    {
        double takeoff_target_alt_m = 80.0;
        double takeoff_thrust_norm = 0.58;
        double takeoff_min_thrust_norm = 0.52;
        double landing_target_alt_m = 0.0;
        double landing_thrust_norm = 0.42;
        double hover_target_alt_m = 80.0;
        double level_flight_target_alt_m = 80.0;
        double level_flight_roll_deg = 0.0;
        double level_flight_pitch_deg = 8.0;
        double level_flight_yaw_rate_radps = 0.0;
        double level_flight_thrust_norm = 0.52;
        double attitude_hold_roll_deg = 0.0;
        double attitude_hold_pitch_deg = 0.0;
        double attitude_hold_yaw_rate_radps = 0.0;
        double attitude_hold_thrust_norm = 0.49;
        bool zero_thrust_glide_disabled = true;
        bool zero_thrust_glide_enabled = true;
        double zero_thrust_glide_thrust_norm_threshold = 0.001;
        double zero_thrust_glide_roll_deg = 0.0;
        double zero_thrust_glide_pitch_deg = -3.0;
        double zero_thrust_recovery_glide_speed_mps = 10.0;
        double zero_thrust_recovery_glide_sink_rate_mps = 1.0;
        double altitude_hold_gain = 0.018;
        double vertical_speed_damping = 0.035;
        double attitude_hold_rate_gain = 1.8;
        double min_control_thrust_norm = 0.0;
        double max_control_thrust_norm = 0.8;
    };

    struct ControlCommand
    {
        double target_alt_m = 0.0;
        double roll_deg = 0.0;
        double pitch_deg = 0.0;
        double yaw_rate_radps = 0.0;
        double thrust_norm = 0.0;
    };

    enum class WaypointGuidancePhase
    {
        Idle,
        TakingOff,
        EnRoute,
        Holding,
        Landing,
        OrbitCapture,
        Orbiting,
        Complete
    };

    struct WaypointGuidanceSettings
    {
        bool enabled = false;
        bool loop_waypoints = false;
        bool land_at_end = false;
        double takeoff_alt_m = 80.0;
        double acceptance_radius_m = 60.0;
        double acceptance_altitude_m = 15.0;
        double flythrough_radius_scale = 3.0;
        double flythrough_away_scale = 1.1;
        double flythrough_away_bias_m = 5.0;
        double landing_approach_dist_m = 500.0;
        double landing_target_alt_m = 0.5;
        double landing_complete_alt_m = 2.0;
        double orbit_altitude_floor_m = -1.0;
        double orbit_radius_m = 0.0;
        double orbit_min_radius_m = 200.0;
        double orbit_max_radius_m = 500.0;
        bool orbit_capture_enabled = true;
        bool orbit_capture_entry_waypoint_enabled = false;
        double orbit_capture_radius_ratio = 1.0;
        double orbit_capture_entry_radius_scale = 1.0;
        double orbit_capture_trigger_radius_scale = 1.6;
        double orbit_capture_acceptance_m = 60.0;
        double orbit_capture_radius_tolerance_scale = 0.25;
        double orbit_capture_heading_acceptance_deg = 60.0;
        double orbit_entry_ramp_time_s = 10.0;
        double orbit_tangent_offset_deg = 90.0;
        double orbit_heading_gain_scale = 0.5;
        double orbit_radius_bank_deg = 3.0;
        double orbit_radius_heading_gain_deg_per_m = 0.08;
        double orbit_radius_heading_limit_deg = 45.0;
        double orbit_radial_velocity_lookahead_s = 6.0;
        double orbit_radius_bank_gain_deg_per_m = 0.02;
        double orbit_radius_bank_limit_deg = 12.0;
        double orbit_max_bank_deg = 12.0;
        double orbit_pitch_limit_deg = 6.0;
        double orbit_yaw_rate_limit_scale = 1.25;
        double orbit_acquisition_yaw_rate_limit_scale = 3.0;
        double orbit_yaw_rate_command_scale = 1.0;
        double orbit_capture_yaw_rate_command_scale = 0.25;
        double orbit_beta_damping_gain = 0.45;
        double roll_heading_gain = 0.8;
        double max_bank_deg = 35.0;
        double pitch_altitude_gain = 0.3;
        double max_pitch_deg = 15.0;
        double attitude_gain = 3.0;
        double yaw_gain = 1.5;
        bool fixed_wing_coordinated_turn_enabled = true;
        double fixed_wing_coordinated_turn_gain = 1.0;
        double fixed_wing_coordinated_turn_min_speed_mps = 12.0;
        bool fixed_wing_direct_yaw_rate_enabled = false;
        double fixed_wing_yaw_rate_scale = 0.4;
        double fixed_wing_min_waypoint_spacing_m = 600.0;
        bool fixed_wing_start_from_first_waypoint = true;
        bool fixed_wing_wait_for_waypoints_before_default_speed = true;
        double cruise_airspeed_mps = 25.0;
        double cruise_thrust_norm = 0.55;
        double speed_thrust_gain = 0.02;
        double min_fixed_wing_thrust_norm = 0.30;
        double min_thrust_norm = 0.15;
        double max_thrust_norm = 0.80;
        double multicopter_max_speed_mps = 15.0;
        double multicopter_position_gain = 0.45;
        double multicopter_velocity_gain = 0.35;
        double max_roll_rate_radps = 2.0;
        double max_pitch_rate_radps = 1.5;
        double max_yaw_rate_radps = 1.5;
        bool rate_limiter_enabled = true;
        double rate_limiter_thrust_per_s = 0.5;
        double rate_limiter_rate_radps2 = 4.0;
        double rate_limiter_dt_max_s = 0.5;
        double control_substep_dt_max_s = 0.2;
        int control_substep_count_max = 16;
        int high_speed_control_substep_count_max = 8;
        double sim_speed_multiplier = 1.0;
    };

    struct WaypointGuidanceWaypoint
    {
        double lon_deg = 0.0;
        double lat_deg = 0.0;
        double alt_m = 0.0;
        int ref = 0;
        double hold_s = 0.0;
    };

    struct WaypointGuidanceRuntime
    {
        WaypointGuidancePhase phase = WaypointGuidancePhase::Idle;
        int waypoint_index = 0;
        double hold_elapsed_s = 0.0;
        double phase_elapsed_s = 0.0;
        double closest_wp_dist_m = 0.0;
        double terminal_orbit_alt_m = -1.0;
        double terminal_orbit_entry_lon_deg = 0.0;
        double terminal_orbit_entry_lat_deg = 0.0;
        bool terminal_orbit_entry_valid = false;
        bool has_previous_input = false;
        Px4CtbrInput previous_input;
    };

    struct GroundContactSettings
    {
        bool crash_on_ground_contact = true;
        bool ground_contact_use_elevation_service = true;
        double ground_contact_default_elevation_m = 0.0;
        double ground_contact_margin_m = 0.0;
        int ground_contact_elevation_timeout_ms = 80;
        double ground_contact_elevation_query_interval_s = 1.0;
        int ground_contact_elevation_batch_resolution = 10;
        double ground_contact_elevation_preload_margin_deg = 0.01;
        double ground_contact_crash_down_speed_mps = 5.0;
        double ground_contact_crash_horizontal_speed_mps = 50.0;
        double ground_contact_safe_tilt_deg = 15.0;
    };

    struct WindSettings
    {
        bool wind_enabled = true;
        bool wind_use_weather_service = true;
        double wind_default_speed_mps = 0.0;
        double wind_default_direction_deg = 0.0;
        int wind_query_timeout_ms = 80;
        double wind_query_interval_s = 1.0;
        double wind_drift_gain = 1.0;
        bool wind_drift_resistance_scale = false;
        bool wind_loss_of_control_enabled = true;
        double wind_resistance_mps = 10.0;
        bool fixed_wing_wind_stall_enabled = true;
        double fixed_wing_wind_stall_roll_deg = 20.0;
        double fixed_wing_wind_stall_pitch_deg = -10.0;
        double fixed_wing_wind_stall_glide_speed_mps = 8.0;
        double fixed_wing_wind_stall_sink_rate_mps = 3.0;
    };

    struct WindSample
    {
        bool valid = false;
        double speed_mps = 0.0;
        double direction_deg = 0.0;
        px4_ctbr::Vec3 ned_mps {0.0, 0.0, 0.0};
    };

    struct ManualTestOverrides
    {
        QString label;
        bool reset_state = false;
        bool has_reset_hgt_m = false;
        double reset_hgt_m = 0.0;
        bool has_reset_roll_deg = false;
        double reset_roll_deg = 0.0;
        bool has_reset_pitch_deg = false;
        double reset_pitch_deg = 0.0;
        bool has_reset_yaw_deg = false;
        double reset_yaw_deg = 0.0;
        bool reset_velocity = false;
        double reset_airspeed_mps = 0.0;
        double reset_vertical_speed_down_mps = 0.0;
        bool set_wind_override = false;
        bool clear_wind_override = false;
        WindSample wind_override;
    };

    static Px4CtbrConfig configFromJson(const QJsonObject& dyn_settings);
    static ControlSettings controlSettingsFromJson(const QJsonObject& dyn_settings,
                                                   const Px4CtbrConfig& cfg);
    static WaypointGuidanceSettings waypointGuidanceSettingsFromJson(const QJsonObject& dyn_settings);
    static GroundContactSettings groundContactSettingsFromJson(const QJsonObject& dyn_settings);
    static WindSettings windSettingsFromJson(const QJsonObject& dyn_settings);
    static bool parseInput(const QJsonObject& pjo,
                           const Px4CtbrInput& base_input,
                           Px4CtbrInput& parsed_input);
    static bool parseControlCommand(const QJsonObject& pjo,
                                    const ControlCommand& base_command,
                                    ControlCommand& parsed_command);
    static QJsonObject commandObjectFromParams(const QJsonObject& pjo);
    static bool readObjectNumber(const QJsonObject& object,
                                 std::initializer_list<const char*> keys,
                                 double& value);
    static bool readObjectBool(const QJsonObject& object,
                               std::initializer_list<const char*> keys,
                               bool& value);
    static QJsonArray flattenWaypointArray(const QJsonArray& waypoint_array);
    static double readWaypointHoldSeconds(const QJsonObject& object);
    static double guidanceWaypointDistanceMeters(const WaypointGuidanceWaypoint& from,
                                                 const WaypointGuidanceWaypoint& to);
    static double finiteOr(double value, double fallback);
    static px4_ctbr::Vec3 windNedFromSpeedDirection(double speed_mps, double direction_deg);
    static bool readWeatherWind(const QJsonObject& weather, WindSample& sample);
    static bool readElevation(const QJsonObject& elevation, double fallback, double& ground_elevation_m);
    static bool parseManualTestOverrides(const QJsonObject& pjo, ManualTestOverrides& overrides);

    void ensureModelInitialized(double lon,
                                double lat,
                                double hgt,
                                int ref,
                                double roll,
                                double pitch,
                                double azimuth);
    void resetWaypointGuidanceRuntime();
    void filterWaypointGuidanceWaypointsForVehicle();
    bool waypointGuidanceAvailable() const;
    double initialWaypointGuidanceAzimuth(double fallback_deg) const;
    bool updateWaypointGuidanceInput(double dt_s, bool advance_state);
    void advanceWaypointGuidancePhase(double dt_s);
    void advanceWaypointGuidanceRoute();
    WaypointGuidanceWaypoint activeGuidanceTarget() const;
    WaypointGuidanceWaypoint landingGuidanceTarget() const;
    double safeTerminalOrbitAltitude(double waypoint_alt_m, double current_alt_m) const;
    void setWaypointGuidancePhase(WaypointGuidancePhase phase);
    bool currentGuidanceWaypointReached(double distance_m,
                                        const WaypointGuidanceWaypoint& target) const;
    bool currentGuidanceWaypointFlyThroughReached(double distance_m);
    Px4CtbrInput guidanceInputForTarget(const WaypointGuidanceWaypoint& target,
                                        bool orbit) const;
    Px4CtbrInput fixedWingGuidanceInput(const WaypointGuidanceWaypoint& target,
                                        bool orbit) const;
    Px4CtbrInput multicopterGuidanceInput(const WaypointGuidanceWaypoint& target) const;
    Px4CtbrInput rateLimitedGuidanceInput(const Px4CtbrInput& target_input,
                                          double dt_s,
                                          bool advance_state);
    void applyControlDefaultsForMode(int mode, const QJsonObject& pjo);
    void applyManualTestOverrides(const ManualTestOverrides& overrides);
    void updateInputForCurrentMode(double dt_s = 0.0, bool advance_guidance_state = false);
    void applyFixedWingZeroThrustStallControl();
    double requestedThrustNormForCurrentMode() const;
    bool zeroThrustGlideAllowed() const;
    void updateFixedWingZeroThrustStallState(double requested_thrust_norm);
    Px4CtbrInput fixedWingZeroThrustStallInput() const;
    Px4CtbrInput fixedWingWindStallInput(const WindSample& wind) const;
    Px4CtbrInput inputFromControlCommand(bool use_altitude_hold,
                                         bool bound_for_takeoff,
                                         bool bound_for_landing) const;
    double altitudeHoldThrust(double target_alt_m,
                              double base_thrust_norm,
                              bool bound_for_takeoff,
                              bool bound_for_landing) const;
    double attitudeRateCommand(double target_deg,
                               double current_deg,
                               double max_rate_radps) const;
    WindSample defaultWindSample() const;
    px4_ctbr::Vec3 windDriftNedForSample(const WindSample& wind) const;
    void updateWindForCurrentPosition(double dt_s);
    void requestWindForPositionAsync(double lon, double lat, double hgt);
    bool shouldLoseControlFromWind(const WindSample& wind) const;
    bool shouldEnterFixedWingWindStall(const WindSample& wind) const;
    void markWindLossOfControl(double lon,
                               double lat,
                               double hgt,
                               int ref,
                               double roll,
                               double pitch,
                               double azimuth,
                               const WindSample& wind);
    QString groundElevationSampleId() const;
    void prepareGroundElevationForMotionRange();
    double groundElevationM(double lon, double lat, int ref, double dt_s);
    void applyGroundContact(double& lon,
                            double& lat,
                            double& hgt,
                            int& ref,
                            double& roll,
                            double& pitch,
                            double& azimuth,
                            double dt_s);
    bool shouldCrashOnGroundContact(double roll, double pitch) const;
    void applySafeGroundContact(double& lon,
                                double& lat,
                                double& hgt,
                                int& ref,
                                double& roll,
                                double& pitch,
                                double& azimuth,
                                double ground_elevation_m);
    void markCrashed(double lon,
                     double lat,
                     double& hgt,
                     int ref,
                     double ground_elevation_m,
                     double roll,
                     double pitch,
                     double azimuth,
                     const CrashOutcome& outcome);
    void logDiagnostics(const QString& event,
                        double dt_s,
                        bool force = false,
                        const CrashOutcome* crash_override = nullptr);
    QString lossControlModeName(const Px4CtbrAeroState& aero) const;
    QString waypointGuidancePhaseName(WaypointGuidancePhase phase) const;
    double configuredGlideSpeedMps(const QString& loss_control_mode) const;
    void capturePrevFromCurrent();
    void writeCurrentFromModel();
    void writeCurrent(double lon,
                      double lat,
                      double hgt,
                      int ref,
                      double roll,
                      double pitch,
                      double azimuth);
    bool isTerminated() const;

private:
    const QString native_plugin_name_ = "iagnt_dynamics_px4_ctbr";

    Px4CtbrConfig cfg_;
    ControlSettings ctl_;
    WaypointGuidanceSettings waypoint_guidance_;
    WaypointGuidanceRuntime waypoint_guidance_runtime_;
    std::vector<WaypointGuidanceWaypoint> waypoint_guidance_waypoints_;
    GroundContactSettings ground_;
    WindSettings wind_;
    WindSample current_wind_;
    ControlCommand control_command_;
    Px4CtbrInput current_input_;
    Px4CtbrSixDofModel model_;
    std::unique_ptr<EnvServiceClient> weather_client_;
    QThread* weather_client_owner_thread_ = nullptr;
    bool model_initialized_ = false;
    bool crashed_ = false;
    bool wind_lost_control_ = false;
    bool zero_thrust_stall_active_ = false;
    bool wind_stall_active_ = false;
    bool waypoint_guidance_suppressed_ = false;
    bool elevation_connect_failed_ = false;
    bool weather_connect_failed_ = false;
    bool weather_query_in_flight_ = false;
    double ground_elevation_m_ = 0.0;
    double ground_elevation_query_elapsed_s_ = 1.0;
    double wind_query_elapsed_s_ = 1.0;
    double diagnostic_log_elapsed_s_ = 0.0;
    bool diagnostic_log_enabled_ = false;
    double diagnostic_log_interval_s_ = 1.0;
    bool wind_query_position_valid_ = false;
    double last_wind_query_lon_ = 0.0;
    double last_wind_query_lat_ = 0.0;
    bool ground_elevation_valid_ = false;
    QString ground_elevation_source_;
    QString ground_elevation_error_;
    bool manual_wind_override_active_ = false;
    WindSample manual_wind_override_;
    QString active_test_label_;
    int current_mode_ = Idle;
    QJsonArray mode_settings_ja_;

    double current_lon_ = 0.0;
    double current_lat_ = 0.0;
    double current_hgt_ = 0.0;
    int current_ref_ = 0;
    double current_roll_ = 0.0;
    double current_pitch_ = 0.0;
    double current_azimuth_ = 0.0;

    double prev_lon_ = 0.0;
    double prev_lat_ = 0.0;
    double prev_hgt_ = 0.0;
    int prev_ref_ = 0;
    double prev_roll_ = 0.0;
    double prev_pitch_ = 0.0;
    double prev_azimuth_ = 0.0;
    FlightEnvelopeState last_logged_envelope_state_ = FlightEnvelopeState::Normal;
    CrashSeverity last_logged_crash_severity_ = CrashSeverity::None;
};

#endif // IAGNT_DYNAMICS_PX4_CTBR_H
