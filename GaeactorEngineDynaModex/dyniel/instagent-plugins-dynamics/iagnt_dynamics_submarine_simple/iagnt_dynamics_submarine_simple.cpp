#include "iagnt_dynamics_submarine_simple.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_submarine_simple::iagnt_dynamics_submarine_simple(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_submarine_simple::~iagnt_dynamics_submarine_simple()
{
}

iagnt::DynamicsBase *iagnt_dynamics_submarine_simple::create_plugin(QObject *parent)
{
    iagnt_dynamics_submarine_simple* t(new iagnt_dynamics_submarine_simple(parent));
    return t;
}

void iagnt_dynamics_submarine_simple::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_submarine_simple::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    {
        auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();

        /**
         *
            "dynSettings" : {
                "V_max": 15.0,
                "V_min": 0.0,
                "a_max": 2.0,
                "omega_max": 0.01,
                "d_slow": 1000.0,
                "port_lon" : 117.98597037375748,
                "port_lat" : 21.87409170824246,
                "port_alt" :     0,
                "port_azimuth" : 12.0,
                "port_speed" :   0.0
            }

         */
        auto vmax = dynSettings["V_max"].toDouble(15.0);
        auto vmin = dynSettings["V_min"].toDouble(0.0);
        auto amax = dynSettings["a_max"].toDouble(2.0);
        auto omega_max = dynSettings["omega_max"].toDouble(0.2);
        auto d_slow = dynSettings["d_slow"].toDouble(5000.0);
        auto dist_idle = dynSettings["dist_idle"].toDouble(30.0);

        subm_.init(vmax, vmin, amax, omega_max, d_slow, dist_idle);

        auto port_lon = dynSettings["port_lon"].toDouble(117.98597037375748);
        auto port_lat = dynSettings["port_lat"].toDouble(21.87409170824246);
        auto port_alt = dynSettings["port_alt"].toDouble(0.0);
        auto port_azimuth = dynSettings["port_azimuth"].toDouble(35.8);
        auto port_speed = dynSettings["port_speed"].toDouble(15.0);

        subm_.resetMode(port_lon,
                        port_lat,
                        port_alt);

        auto modeSettings = dynSettings["modeSettings"].toArray();
        mode_settings_ja_ = modeSettings;

        is_1st_located_ = false;

    }
}

void iagnt_dynamics_submarine_simple::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_submarine_simple::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_submarine_simple::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

        // 只在想定第一次初始化时，影响潜航器初始位置
//        if (!is_1st_located_)
        {

            // 使用想定给定路径第一点初始化潜航器初始位置
            subm_.resetMode(wp.lon_,
                            wp.lat_,
                            wp.hgt_);

            break;

            // 不在接受新的初始化操作
            is_1st_located_ = true;
        }


    }



}

void iagnt_dynamics_submarine_simple::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_submarine_simple::step(double &lon,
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

    subm_.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
    this->agent()->set_speed(subm_.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_submarine_simple::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_submarine_simple::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_submarine_simple::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_submarine_simple::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_submarine_simple::quit()
{
}


QList<int> iagnt_dynamics_submarine_simple::get_modes() const
{
    /**
     *
    enum WorkingMode
    {
        EjectTakeOff = 0,
        ReturnCarrier = 1,
        Loitering = 2,
        GoAround = 3,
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
      << 32
      << 999;
    return r;
}

bool iagnt_dynamics_submarine_simple::prepare_mode(int mode, QJsonObject pjo)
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
        auto ret = subm_.shiftMode(mode, params, immd); // cbaircraft_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_submarine_simple::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_submarine_simple::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_submarine_simple::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_submarine_simple::get_current_mode()
{
    return subm_.getMode();
}
