#include "iagnt_dynamics_loiter_munition.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_loiter_munition::iagnt_dynamics_loiter_munition(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_loiter_munition::~iagnt_dynamics_loiter_munition()
{
}

iagnt::DynamicsBase *iagnt_dynamics_loiter_munition::create_plugin(QObject *parent)
{
    iagnt_dynamics_loiter_munition* t(new iagnt_dynamics_loiter_munition(parent));
    return t;
}

void iagnt_dynamics_loiter_munition::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_loiter_munition::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    {
        auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();

        /**
         *
            "dynSettings" : {
                "V_max" : 270.0,
                "V_min" : 200.0,
                "a_max" : 3,
                "omega_max" : 0.052,
                "d_slow" : 5000.0,

                "platform_lon" : 117.98597037375748,
                "platform_lat" : 21.87409170824246,
                "platform_alt" :     0,
                "platform_azimuth" : 35.8,
                "platform_speed" :   15.0
            }

         */
        auto vmax = dynSettings["V_max"].toDouble(270.0);
        auto vmin = dynSettings["V_min"].toDouble(200.0);
        auto amax = dynSettings["a_max"].toDouble(3.0);
        auto omega_max = dynSettings["omega_max"].toDouble(0.052);
        auto d_slow = dynSettings["d_slow"].toDouble(5000.0);

        lm_.init(vmax, vmin, 1.2 * vmin, vmin, amax, omega_max, d_slow);

        auto platform_lon = dynSettings["platform_lon"].toDouble(117.98597037375748);
        auto platform_lat = dynSettings["platform_lat"].toDouble(21.87409170824246);
        auto platform_alt = dynSettings["platform_alt"].toDouble(0.0);
        auto platform_azimuth = dynSettings["platform_azimuth"].toDouble(35.8);
        auto platform_speed = dynSettings["platform_speed"].toDouble(15.0);

//        lm_.resetTargetMode(platform_lon,
        //                            platform_lat,
        //                            platform_alt,
        //                            platform_azimuth,
        //                            platform_speed);

        lm_.resetPlatformMode(platform_lon,
                              platform_lat,
                              platform_alt,
                              platform_azimuth,
                              platform_speed);

        auto modeSettings = dynSettings["modeSettings"].toArray();
        mode_settings_ja_ = modeSettings;
    }
}

void iagnt_dynamics_loiter_munition::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_loiter_munition::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_loiter_munition::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    if(wpja.size() > 0) {
        auto ori_wp_jo = wpja.at(0).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(ori_wp_jo);
        auto platform_az = lm_.getPlatformAzimuth();
        auto platform_spd = lm_.getPlatformSpeed();
        lm_.resetPlatformMode(wp.lon_, wp.lat_, wp.hgt_, platform_az, platform_spd);

        auto target_az = lm_.getTargetAzimuth();
        auto target_spd = lm_.getTargetSpeed();
        lm_.resetTargetMode(wp.lon_, wp.lat_, wp.hgt_, target_az, target_spd);
    }

    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

    }

}

void iagnt_dynamics_loiter_munition::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_loiter_munition::step(double &lon,
                              double &lat,
                              double &hgt,
                              int &ref,
                              double &roll,
                              double &pitch,
                              double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }
    double yawt = 0.0;

    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    lm_.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
    this->agent()->set_speed(lm_.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_loiter_munition::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_loiter_munition::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_loiter_munition::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_loiter_munition::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_loiter_munition::quit()
{
}

QList<int> iagnt_dynamics_loiter_munition::get_modes() const
{
    /**
     *
    enum WorkingMode
    {
        LaunchTakeOff = 0,
        ConfirmAttack = 1,
        Form8Loitering = 2,
        CancelAttack = 3,
        NewHeading = 20,
        NewHeadings = 21,
        PolygonHeadings = 22,
        ChangePlatformParams = 31,
        AttachedIdle = 999
    };

     *
     */
    QList<int> r;
    r << 0
      << 1
      << 2
      << 3
      << 20
      << 21
      << 22
      << 31
      << 999;
    return r;
}

bool iagnt_dynamics_loiter_munition::prepare_mode(int mode, QJsonObject pjo)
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
        auto ret = lm_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_loiter_munition::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_loiter_munition::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_loiter_munition::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_loiter_munition::get_current_mode()
{
    return lm_.getMode();
}
