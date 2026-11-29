#include "iagnt_dynamics_refined_aircraft.h"
#include "InstagentWaypointPack.h"
#include <iostream>

iagnt_dynamics_refined_aircraft::iagnt_dynamics_refined_aircraft(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_refined_aircraft::~iagnt_dynamics_refined_aircraft()
{
}

iagnt::DynamicsBase *iagnt_dynamics_refined_aircraft::create_plugin(QObject *parent)
{
    iagnt_dynamics_refined_aircraft* t(new iagnt_dynamics_refined_aircraft(parent));
    return t;
}

void iagnt_dynamics_refined_aircraft::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);
}

void iagnt_dynamics_refined_aircraft::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    {
        auto max_speed_ = dynSettings["maxSpeed"].toDouble(300);
        auto min_speed_ = dynSettings["minSpeed"].toDouble(10);
        auto max_roll_rate_ = dynSettings["maxRollRate"].toDouble(4.5);
        auto max_pitch_rate_ = dynSettings["maxPitchRate"].toDouble(3.0);
        auto max_yaw_rate_ = dynSettings["maxYawRate"].toDouble(30.52);
        auto max_accel_ = dynSettings["maxAccel"].toDouble(20);
        refined_aircraft_.init_constraints(max_speed_, min_speed_, max_roll_rate_, max_pitch_rate_, max_yaw_rate_, max_accel_);
    }
    mode_settings_ja_ = dynSettings["modeSettings"].toArray();

    // Initialize refined aircraft state with defaults
    // If the agent has an initial position, it should ideally be set here or via initial update
}

void iagnt_dynamics_refined_aircraft::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_refined_aircraft::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_refined_aircraft::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);


    if (!wpja.isEmpty()) {
        auto wpjo0 = wpja.first().toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);
        double lat = wp.lat_, lon = wp.lon_, alt = wp.hgt_, speed = wp.speed_, heading = wp.yaw_;
        refined_aircraft_.init(lat, lon, alt, speed, heading);
    } else {
        refined_aircraft_.init(26.290066266508575, 117.74605081546821, 0, 0, 0);
    }

    // todo how to response auto mode
}

void iagnt_dynamics_refined_aircraft::prepare(QStringList &errors)
{
    Q_UNUSED(errors);
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_refined_aircraft::step(double &lon,
                              double &lat,
                              double &hgt,
                              int &ref,
                              double &roll,
                              double &pitch,
                              double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        // Warning: dt is zero
    }
    
    double yaw = 0.0; // output yaw from dynamics, distinct from azimuth if needed

    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    // Execute dynamics step
    refined_aircraft_.step(dt, lon, lat, hgt, ref, roll, pitch, yaw, azimuth);
    
    // Update agent speed
    this->agent()->set_speed(refined_aircraft_.getSpeed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_refined_aircraft::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_refined_aircraft::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_refined_aircraft::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_refined_aircraft::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_refined_aircraft::quit()
{
}


QList<int> iagnt_dynamics_refined_aircraft::get_modes() const
{
    QList<int> r;
    r << RefinedAircraft::Idle
      << RefinedAircraft::ManualControl
      << RefinedAircraft::AutomaticNavigation
      << RefinedAircraft::ManualControlHeading
      << RefinedAircraft::ManualControlAltitude
      << RefinedAircraft::ManualControlSpeed
      << 100; // 100 for Manual Input Update
    return r;
}

bool iagnt_dynamics_refined_aircraft::prepare_mode(int mode, QJsonObject pjo)
{
    auto extract_params_in_pjo = [](QJsonObject pjo) -> std::vector<double> {
        std::vector<double> r;
        auto paramsja = pjo["params"].toArray();
        for (auto j = 0, nj = paramsja.size(); j < nj; ++j) {
            r.push_back(paramsja.at(j).toDouble());
        }
        return r;
    };

    auto extract_perform_rightnow = [](QJsonObject pjo) -> bool {
        auto immd = pjo["immediately"].toBool(false);
        return immd;
    };
    if (!check_mode(mode, pjo)) {
        return false;
    }
    // The scenario may not provide an initial route pack. Synchronize the
    // internal aircraft state from the live Agent before every external mode
    // change so a route starts at the current platform position instead of at
    // a hard-coded fallback or at its first target waypoint.
    if (this->agent()) {
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;
        double roll = 0.0;
        double pitch = 0.0;
        double azimuth = 0.0;
        this->agent()->position(lon, lat, hgt, ref);
        this->agent()->attitude(roll, pitch, azimuth);
        refined_aircraft_.init(lat, lon, hgt, this->agent()->speed(), azimuth);
    }
    auto params = extract_params_in_pjo(pjo);
    auto immd = extract_perform_rightnow(pjo);
    refined_aircraft_.shift_mode(mode, params, immd);

    return true;
}

bool iagnt_dynamics_refined_aircraft::shift_mode(int mode)
{
    // Shift mode usually commits the prepared mode.
    // In our simple implementation, prepare_mode already sets the mode or updates inputs.
    // But for strict compliance, we might want to store pending mode in prepare and commit in shift.
    // However, given the existing code structure in other plugins often does it directly or calls an internal shiftMode.
    return true;
}

bool iagnt_dynamics_refined_aircraft::check_mode(int mode, QJsonObject pjo)
{
    return get_modes().contains(mode);
}

QList<int> iagnt_dynamics_refined_aircraft::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_refined_aircraft::get_current_mode()
{
    return refined_aircraft_.getMode();
}
