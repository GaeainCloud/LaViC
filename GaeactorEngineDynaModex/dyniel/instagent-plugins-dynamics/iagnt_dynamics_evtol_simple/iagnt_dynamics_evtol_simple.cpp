#include "iagnt_dynamics_evtol_simple.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_evtol_simple::iagnt_dynamics_evtol_simple(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_evtol_simple::~iagnt_dynamics_evtol_simple()
{
}

iagnt::DynamicsBase *iagnt_dynamics_evtol_simple::create_plugin(QObject *parent)
{
    iagnt_dynamics_evtol_simple* t(new iagnt_dynamics_evtol_simple(parent));
    return t;
}

void iagnt_dynamics_evtol_simple::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_evtol_simple::initialize(const QJsonObject &initjo)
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
                "d_slow" : 800.0,
                "h_slow" : 20.0,
                "platform_lon" : 117.98597037375748,
                "platform_lat" : 21.87409170824246,
                "platform_alt" :     0
            }

         */
        auto vmax = dynSettings["V_max"].toDouble(270.0);
        auto vmin = dynSettings["V_min"].toDouble(200.0);
        auto amax = dynSettings["a_max"].toDouble(3.0);
        auto omega_max = dynSettings["omega_max"].toDouble(0.052);
        auto d_slow = dynSettings["d_slow"].toDouble(5000.0);
        auto h_slow = dynSettings["h_slow"].toDouble(20.0);

        evtol_.init(vmax, vmin, 1.2 * vmin, vmin, amax, omega_max, d_slow, h_slow);

        auto platform_lon = dynSettings["platform_lon"].toDouble(117.98597037375748);
        auto platform_lat = dynSettings["platform_lat"].toDouble(21.87409170824246);
        auto platform_alt = dynSettings["platform_alt"].toDouble(0.0);

        evtol_.resetMode(platform_lon,
                              platform_lat,
                              platform_alt);

        auto modeSettings = dynSettings["modeSettings"].toArray();
        mode_settings_ja_ = modeSettings;
    }

    env_client_.reset(new EnvServiceClient());
    env_connected_ = env_client_->connectToService();
}

void iagnt_dynamics_evtol_simple::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_evtol_simple::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_evtol_simple::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    //{
        // test
        // evtol_.resetMode(118.28878584927998, 21.790356006082916, 0);
        // std::vector<double> params;
        // evtol_.shiftMode(0, params, false);

        // evtol_.append_polygon_waypoint(        118.28878584927998,
        //                                          21.790356006082916,
        //                                          500.0);
        // evtol_.append_polygon_waypoint(            118.33871475137369,
        //                                21.793477562734367,
        //                                500.0);
        // evtol_.append_polygon_waypoint(            118.37463180361885,
        //                                21.76890177789194,
        //                                500.0);
        // evtol_.append_polygon_waypoint(            118.35950883425164,
        //                                21.728079120808005,
        //                                500.0);
        // evtol_.append_polygon_waypoint(            118.30657844146953,
        //                                21.72061566074612,
        //                                500.0);
        // evtol_.append_polygon_waypoint(            118.27278805679128,
        //                                21.745638674889804,
        //                                500.0);
    //}

     if(wpja.size() > 0) {
         auto ori_wp_jo = wpja.at(0).toObject();
         iagnt::InstagentWaypointEx wp;
         wp.from_json_object(ori_wp_jo);
         evtol_.resetMode(wp.lon_, wp.lat_, wp.hgt_);
         // 如果要填充航线的话，需要预先填充一个垂起点，否则飞机会直接跑掉
         std::vector<double> params;
         evtol_.shiftMode(0, params, false);
     }
     // evtol 默认使用闭合路径
     for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
         auto wpjo0 = wpja.at(j).toObject();
         iagnt::InstagentWaypointEx wp;
         wp.from_json_object(wpjo0);

         if (use_correction) {
             // 使用修正量
             iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
         }
         // 和上面垂起一起使用
         evtol_.append_polygon_waypoint(wp.lon_, wp.lat_, wp.hgt_);
     }
}

void iagnt_dynamics_evtol_simple::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_evtol_simple::step(double &lon,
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

    if (env_connected_) {
        env_query_counter_++;
        if (env_query_counter_ % 10 == 0) {
            QJsonObject params{ { "lat", this->current_lat_ }, { "lon", this->current_lon_ }, { "alt", this->current_hgt_ } };
            QJsonObject feature = env_client_->requestSync(QStringLiteral("getWeather"), params, 200);
            QJsonObject props = feature.value("properties").toObject();
            last_wind_speed_ = props.value("windSpeed").toDouble(0);
            last_wind_direction_ = props.value("windDirection").toDouble(0);
        }
        evtol_.set_wind(last_wind_speed_, last_wind_direction_);
    }

    evtol_.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
    this->agent()->set_speed(evtol_.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_evtol_simple::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_evtol_simple::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_evtol_simple::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_evtol_simple::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_evtol_simple::quit()
{
}

QList<int> iagnt_dynamics_evtol_simple::get_modes() const
{
    /**
     *
    enum WorkingMode
    {
        EjectTakeOff = 0,
        ReturnCarrier = 1,
        Hovering = 2,
        Resume = 3,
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
      << 41
      << 999;
    return r;
}

bool iagnt_dynamics_evtol_simple::prepare_mode(int mode, QJsonObject pjo)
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
        auto ret = evtol_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_evtol_simple::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_evtol_simple::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_evtol_simple::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_evtol_simple::get_current_mode()
{
    return evtol_.getMode();
}
