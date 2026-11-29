#include "iagnt_dynamics_missile_targeting.h"
#include "InstagentWaypointPack.h"

#include <algorithm>

namespace
{
constexpr double kMinOperationalMissileMaxSpeed = 2200.0;
constexpr double kMinOperationalMissileMaxAcceleration = 80.0;
constexpr double kMinOperationalMissileMaxThrust = 1200000.0;
constexpr double kMinOperationalMissileBurnTime = 180.0;
}

iagnt_dynamics_missile_targeting::iagnt_dynamics_missile_targeting(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_missile_targeting::~iagnt_dynamics_missile_targeting()
{
}

iagnt::DynamicsBase *iagnt_dynamics_missile_targeting::create_plugin(QObject *parent)
{
    iagnt_dynamics_missile_targeting *t(new iagnt_dynamics_missile_targeting(parent));
    return t;
}

void iagnt_dynamics_missile_targeting::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_missile_targeting::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();

    /**
     *
        {
            "missileConfigs" : {
                "missile_type" : "HsiungFeng3",
                "max_speed" : 850,
                "max_acceleration" : 35,
                "max_thrust" : 600000,
                "burn_time" : 60,
                "fuel_mass" : 18000,
                "total_mass" : 24000,
                "drag_coefficient" : 0.6,
                "cross_section_area" : 1.7,
                "lift_coefficient" : 0.25,
                "wing_area" : 2.5
            },
            "targetConfigs" : {
                "target_min_speed" : 0.0,
                "target_max_speed" : 600.0
            },
            "targetState0" : {
                "target_longitude" : 120.70,
                "target_longitude" : 30.15,
                "target_altitude" : 1000.0
            }
        }
     *
     */

    {
        auto missileConfigs = dynSettings["missileConfigs"].toObject();
        auto missile_type = missileConfigs["missile_type"].toString();
        auto max_speed = std::max(missileConfigs["max_speed"].toDouble(),
                                  kMinOperationalMissileMaxSpeed);
        auto max_acceleration = std::max(missileConfigs["max_acceleration"].toDouble(),
                                         kMinOperationalMissileMaxAcceleration);
        auto max_thrust = std::max(missileConfigs["max_thrust"].toDouble(),
                                   kMinOperationalMissileMaxThrust);
        auto burn_time = std::max(missileConfigs["burn_time"].toDouble(),
                                  kMinOperationalMissileBurnTime);
        auto fuel_mass = missileConfigs["fuel_mass"].toDouble();
        auto total_mass = missileConfigs["total_mass"].toDouble();
        auto drag_coefficient = missileConfigs["drag_coefficient"].toDouble();
        auto cross_section_area = missileConfigs["cross_section_area"].toDouble();
        auto lift_coefficient = missileConfigs["lift_coefficient"].toDouble();
        auto wing_area = missileConfigs["wing_area"].toDouble();
        // missile configurations
        this->missile_pronav_.configure_missile(missile_type.toStdString(),
                                                max_speed,
                                                max_acceleration,
                                                max_thrust,
                                                burn_time,
                                                fuel_mass,
                                                total_mass,
                                                drag_coefficient,
                                                cross_section_area,
                                                lift_coefficient,
                                                wing_area);
    }
    {
        auto targetConfigs = dynSettings["targetConfigs"].toObject();
        auto target_min_speed = targetConfigs["target_min_speed"].toDouble();
        auto target_max_speed = targetConfigs["target_max_speed"].toDouble();
        this->missile_pronav_.configure_target(target_max_speed, target_min_speed);
    }
    {
        auto targetState0 = dynSettings["targetState0"].toObject();

        auto target_longitude = targetState0["target_longitude"].toDouble();
        auto target_latitude = targetState0["target_latitude"].toDouble();
        auto target_altitude = targetState0["target_altitude"].toDouble();

        this->missile_pronav_.update_target_state(this->agent()->runtime_delta_t(),
                                                  target_longitude,
                                                  target_latitude,
                                                  target_altitude);
    }

    {
        auto modeSettings = dynSettings["modeSettings"].toArray();
        mode_settings_ja_ = modeSettings;
    }
}

void iagnt_dynamics_missile_targeting::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_missile_targeting::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_missile_targeting::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    if (wpja.size() > 0)
    {
        auto wpjo0 = wpja.at(0).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction)
        {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

        this->current_lon_ = wp.lon_;
        this->current_lat_ = wp.lat_;
        this->current_hgt_ = wp.hgt_;
        this->current_ref_ = wp.ref_;

        this->current_roll_ = wp.roll_;
        this->current_pitch_ = wp.pitch_;
        this->current_azimuth_ = wp.yaw_;

        this->prev_lon_ = wp.lon_;
        this->prev_lat_ = wp.lat_;
        this->prev_hgt_ = wp.hgt_;
        this->prev_ref_ = wp.ref_;

        this->prev_roll_ = wp.roll_;
        this->prev_pitch_ = wp.pitch_;
        this->prev_azimuth_ = wp.yaw_;

        this->missile_pronav_.set_missile_initial_state(wp.lon_,
                                                        wp.lat_,
                                                        wp.hgt_);


    }
}

void iagnt_dynamics_missile_targeting::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_missile_targeting::step(double &lon,
                                            double &lat,
                                            double &hgt,
                                            int &ref,
                                            double &roll,
                                            double &pitch,
                                            double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7)
    {
        std::cout << "------ error dt is zero ------ " << this->agent()->instagent_id() << " " << std::endl;
    }

    double yawt = 0.0;

    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    missile_pronav_.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);

    this->agent()->set_speed(missile_pronav_.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_missile_targeting::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_missile_targeting::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}

void iagnt_dynamics_missile_targeting::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_missile_targeting::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_missile_targeting::quit()
{

}

QList<int> iagnt_dynamics_missile_targeting::get_modes() const
{
    /**
     *
        enum WorkingMode
        {
            Launch = 0,
            SelfDestroy = 1,
            Impact = 2,
            ChangePlatformParams = 30,
            AttachedIdle = 999
        };
     *
     */
    QList<int> r;
    r << 0
      << 1
      << 2
      << 30
      << 31
      << 999;
    return r;
}

bool iagnt_dynamics_missile_targeting::prepare_mode(int mode, QJsonObject pjo)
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

    if (get_modes().contains(mode)) {

        // 获得参数列表
        auto params = extract_params_in_pjo(pjo);
        auto immd = extract_perform_rightnow(pjo);
        auto ret = missile_pronav_.shift_mode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_missile_targeting::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_missile_targeting::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_missile_targeting::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_missile_targeting::get_current_mode()
{
    return this->missile_pronav_.get_mode();
}
