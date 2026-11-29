#include "iagnt_dynamics_uav_ctbr.h"

#include "InstagentWaypointPack.h"

iagnt_dynamics_uav_ctbr::iagnt_dynamics_uav_ctbr(QObject* parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_uav_ctbr::~iagnt_dynamics_uav_ctbr() = default;

iagnt::DynamicsBase* iagnt_dynamics_uav_ctbr::create_plugin(QObject* parent)
{
    return new iagnt_dynamics_uav_ctbr(parent);
}

void iagnt_dynamics_uav_ctbr::bind_agent(iagnt::Instagent* agent)
{
    iagnt::DynamicsBase::bind_agent(agent);
}

void iagnt_dynamics_uav_ctbr::initialize(const QJsonObject& initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    Q_UNUSED(initjo);

    const auto dynSettings = this->plugin_default_settings().value("dynSettings").toObject();
    mode_settings_ja_ = dynSettings.value("modeSettings").toArray();
    const auto airframeTypeText = dynSettings.value("airframe_type").toString("fixed_wing").toLower();
    const auto airframeType = (airframeTypeText == "rotor" || airframeTypeText == "rotary_wing")
        ? UavCtbrDynamics::Rotor
        : UavCtbrDynamics::FixedWing;

    uav_.init_constraints(
        dynSettings.value("cruise_speed").toDouble(15.0),
        dynSettings.value("max_forward_speed").toDouble(22.0),
        dynSettings.value("min_forward_speed").toDouble(0.0),
        dynSettings.value("max_roll_rate").toDouble(45.0),
        dynSettings.value("max_pitch_rate").toDouble(45.0),
        dynSettings.value("max_yaw_rate").toDouble(60.0),
        dynSettings.value("max_roll_deg").toDouble(25.0),
        dynSettings.value("max_pitch_deg").toDouble(20.0),
        dynSettings.value("max_climb_rate").toDouble(5.0),
        dynSettings.value("max_descend_rate").toDouble(3.0),
        dynSettings.value("max_vertical_accel").toDouble(3.0),
        dynSettings.value("manual_damping").toDouble(1.5),
        dynSettings.value("hover_position_gain").toDouble(0.25),
        dynSettings.value("hover_velocity_gain").toDouble(0.8),
        dynSettings.value("waypoint_acceptance_radius").toDouble(8.0),
        dynSettings.value("vertical_takeoff_height").toDouble(30.0),
        dynSettings.value("vertical_landing_height").toDouble(0.0),
        airframeType,
        dynSettings.value("fixed_wing_power_loss_speed_decay").toDouble(1.5),
        dynSettings.value("fixed_wing_power_loss_min_forward_speed").toDouble(2.0),
        dynSettings.value("fixed_wing_power_loss_descend_rate").toDouble(2.0),
        dynSettings.value("rotor_power_loss_speed_decay").toDouble(20.0),
        dynSettings.value("rotor_power_loss_descend_rate").toDouble(15.0),
        dynSettings.value("thrust_zero_epsilon").toDouble(1e-4));

    env_query_interval_steps_ = std::max(1, dynSettings.value("env_query_interval_steps").toInt(10));
    env_reconnect_interval_steps_ = std::max(env_query_interval_steps_,
                                             dynSettings.value("env_reconnect_interval_steps").toInt(50));
    env_client_.reset(new EnvServiceClient(this));
    env_connected_ = false;
    env_request_pending_ = false;
    env_query_counter_ = 0;
    connect(env_client_.data(), &EnvServiceClient::signalConnected, this, [this]() {
        env_connected_ = true;
    });
    connect(env_client_.data(), &EnvServiceClient::signalDisconnected, this, [this]() {
        env_connected_ = false;
        env_request_pending_ = false;
    });
    env_client_->ensureConnected();
    env_connected_ = env_client_->isConnected();

    uav_.initialize_state(118.2897858492799,
                          21.79535600608291,
                          300, 0);
}

void iagnt_dynamics_uav_ctbr::finalize()
{
    env_connected_ = false;
    env_request_pending_ = false;
    env_query_counter_ = 0;
    env_client_.reset();
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_uav_ctbr::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_uav_ctbr::update_runtime_major_waypoints(const QJsonObject& wpkjo)
{
    const auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    double lon_corr = 0.0;
    double lat_corr = 0.0;
    double hgt_corr = 0.0;
    const bool use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    std::vector<UavCtbrDynamics::Waypoint> waypoints;
    waypoints.reserve(static_cast<size_t>(wpja.size()));

    for (const auto& wpv : wpja) {
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpv.toObject());
        if (use_correction) {
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }
        waypoints.push_back({wp.lon_, wp.lat_, wp.hgt_});
    }

    if (!waypoints.empty()) {
        const auto& first = waypoints.front();
        uav_.initialize_state(first.lon, first.lat, first.hgt,
                              this->agent() ? this->agent()->azimuth0() : 0.0);
        current_lon_ = first.lon;
        current_lat_ = first.lat;
        current_hgt_ = first.hgt;
        current_ref_ = 0;
        current_azimuth_ = this->agent() ? this->agent()->azimuth0() : 0.0;
    }

    uav_.load_mission_waypoints(waypoints);
}

void iagnt_dynamics_uav_ctbr::prepare(QStringList& errors)
{
    Q_UNUSED(errors);
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_uav_ctbr::step(double& lon,
                                   double& lat,
                                   double& hgt,
                                   int& ref,
                                   double& roll,
                                   double& pitch,
                                   double& azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();

    prev_lon_ = current_lon_;
    prev_lat_ = current_lat_;
    prev_hgt_ = current_hgt_;
    prev_ref_ = current_ref_;
    prev_roll_ = current_roll_;
    prev_pitch_ = current_pitch_;
    prev_azimuth_ = current_azimuth_;

    update_environment_cache();

    double yaw = current_azimuth_;
    uav_.step(dt, lon, lat, hgt, ref, roll, pitch, yaw, azimuth);

    this->agent()->set_speed(uav_.get_speed());

    current_lon_ = lon;
    current_lat_ = lat;
    current_hgt_ = hgt;
    current_ref_ = ref;
    current_roll_ = roll;
    current_pitch_ = pitch;
    current_azimuth_ = azimuth;
}

void iagnt_dynamics_uav_ctbr::position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = current_lon_;
    lat = current_lat_;
    hgt = current_hgt_;
    ref = current_ref_;
}

void iagnt_dynamics_uav_ctbr::attitude(double& roll, double& pitch, double& azimuth)
{
    roll = current_roll_;
    pitch = current_pitch_;
    azimuth = current_azimuth_;
}

void iagnt_dynamics_uav_ctbr::prev_position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = prev_lon_;
    lat = prev_lat_;
    hgt = prev_hgt_;
    ref = prev_ref_;
}

void iagnt_dynamics_uav_ctbr::prev_attitude(double& roll, double& pitch, double& azimuth)
{
    roll = prev_roll_;
    pitch = prev_pitch_;
    azimuth = prev_azimuth_;
}

void iagnt_dynamics_uav_ctbr::quit()
{
}

QList<int> iagnt_dynamics_uav_ctbr::get_modes() const
{
    QList<int> modes;
    modes << UavCtbrDynamics::VerticalTakeOff
          << UavCtbrDynamics::VerticalLanding
          << UavCtbrDynamics::Hover
          << UavCtbrDynamics::Resume
          << UavCtbrDynamics::ManualCTBR
          << UavCtbrDynamics::ManualC
          << UavCtbrDynamics::ManualT
          << UavCtbrDynamics::ManualB
          << UavCtbrDynamics::ManualR
          << UavCtbrDynamics::PointFlight
          << UavCtbrDynamics::WaypointFlight
          << UavCtbrDynamics::Idle;
    return modes;
}

bool iagnt_dynamics_uav_ctbr::prepare_mode(int mode, QJsonObject pjo)
{
    if (!check_mode(mode, pjo)) {
        return false;
    }

    if (!uav_.initialized()) {
        uav_.initialize_state(current_lon_, current_lat_, current_hgt_, current_azimuth_);
    }

    const auto params = extract_params(pjo);
    const bool immediately = pjo.value("immediately").toBool(false);
    return uav_.shift_mode(mode, params, immediately) == 0;
}

bool iagnt_dynamics_uav_ctbr::shift_mode(int mode)
{
    Q_UNUSED(mode);
    return true;
}

bool iagnt_dynamics_uav_ctbr::check_mode(int mode, QJsonObject pjo)
{
    Q_UNUSED(pjo);
    return get_modes().contains(mode);
}

QList<int> iagnt_dynamics_uav_ctbr::get_mode_details(QJsonArray& mode_details) const
{
    mode_details = mode_settings_ja_;
    return get_modes();
}

int iagnt_dynamics_uav_ctbr::get_current_mode()
{
    return uav_.get_mode();
}

std::vector<double> iagnt_dynamics_uav_ctbr::extract_params(const QJsonObject& pjo)
{
    std::vector<double> params;
    const auto paramsja = pjo.value("params").toArray();
    params.reserve(static_cast<size_t>(paramsja.size()));
    for (const auto& value : paramsja) {
        params.push_back(value.toDouble());
    }
    return params;
}

void iagnt_dynamics_uav_ctbr::update_environment_cache()
{
    ++env_query_counter_;
    uav_.set_environment(last_wind_speed_,
                         last_wind_direction_,
                         last_precipitation_rate_,
                         last_visibility_);

    if (env_query_counter_ % env_query_interval_steps_ != 0) {
        return;
    }

    if (!env_client_) {
        return;
    }

    if (!env_connected_) {
        if (env_query_counter_ % env_reconnect_interval_steps_ == 0) {
            env_client_->ensureConnected();
            env_connected_ = env_client_->isConnected();
        }
        return;
    }

    if (env_request_pending_) {
        return;
    }

    env_request_pending_ = true;
    env_client_->getWeather(current_lat_, current_lon_, current_hgt_,
                            [this](const QJsonObject& feature)
                            {
                                env_request_pending_ = false;
                                if (feature.isEmpty()) {
                                    return;
                                }

                                const QJsonObject props = feature.value("properties").toObject();
                                last_wind_speed_ = props.value("windSpeed").toDouble(props.value("wind_speed").toDouble(last_wind_speed_));
                                last_wind_direction_ = props.value("windDirection").toDouble(props.value("wind_dir").toDouble(last_wind_direction_));
                                last_precipitation_rate_ = props.value("precipitation_rate").toDouble(last_precipitation_rate_);
                                last_visibility_ = props.value("visibility").toDouble(last_visibility_);
                            });
}
