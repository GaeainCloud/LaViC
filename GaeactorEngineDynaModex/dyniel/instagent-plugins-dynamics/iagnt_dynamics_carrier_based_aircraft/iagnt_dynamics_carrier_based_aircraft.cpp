#include "iagnt_dynamics_carrier_based_aircraft.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_carrier_based_aircraft::iagnt_dynamics_carrier_based_aircraft(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_carrier_based_aircraft::~iagnt_dynamics_carrier_based_aircraft()
{
}

iagnt::DynamicsBase *iagnt_dynamics_carrier_based_aircraft::create_plugin(QObject *parent)
{
    iagnt_dynamics_carrier_based_aircraft* t(new iagnt_dynamics_carrier_based_aircraft(parent));
    return t;
}

void iagnt_dynamics_carrier_based_aircraft::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_carrier_based_aircraft::initialize(const QJsonObject &initjo)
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
        auto landing_distance = dynSettings["landing_distance"].toDouble(50.0);
        auto loiter_limit = dynSettings["loiterLimit"].toDouble(12500);

        cbaircraft_.init(vmax, vmin, 1.2 * vmin, vmin, amax, omega_max, d_slow, landing_distance, loiter_limit);

        auto platform_lon = dynSettings["platform_lon"].toDouble(117.98597037375748);
        auto platform_lat = dynSettings["platform_lat"].toDouble(21.87409170824246);
        auto platform_alt = dynSettings["platform_alt"].toDouble(0.0);
        auto platform_azimuth = dynSettings["platform_azimuth"].toDouble(35.8);
        auto platform_speed = dynSettings["platform_speed"].toDouble(15.0);

        cbaircraft_.resetMode(platform_lon,
                              platform_lat,
                              platform_alt,
                              platform_azimuth,
                              platform_speed);

        auto modeSettings = dynSettings["modeSettings"].toArray();
        mode_settings_ja_ = modeSettings;

        // for (auto ims = 0, nms = modeSettings.size(); ims < nms; ++ims) {
        //     auto msjo = modeSettings.at(ims).toObject();
        //     /**
        //      *
        //             "modeIndex" : 2,
        //             "modeName" : "8FormLoitering",
        //             "modeNameI18n" : "8字盘旋",
        //             "modeKeyword" : "Loitering",
        //             "modeParamType" : "Location"
        //      *
        //      */
        //     auto modeIndex = msjo["modeIndex"].toInt();
        //     auto modeName = msjo["modeName"].toString();
        //     auto modeNameI18n = msjo["modeNameI18n"].toString();
        //     auto modeKeyword = msjo["modeKeyword"].toString();
        //     auto modeParamType = msjo["modeParamType"].toString();
        // }
    }


}

void iagnt_dynamics_carrier_based_aircraft::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_carrier_based_aircraft::build_runtime_last_tangent_waypoints()
{
    QJsonArray wpsja;
    int ref = 0;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;

    twp.from_arma({prev_lon_, prev_lat_, prev_hgt_, static_cast<double>(ref) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    twp.from_arma({current_lon_, current_lat_, current_hgt_, static_cast<double>(ref) , 100});
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_carrier_based_aircraft::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    // 把默认航路加载进去
    if(wpja.size() > 0) {
        auto ori_wp_jo = wpja.at(0).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(ori_wp_jo);
        cbaircraft_.resetMode(wp.lon_, wp.lat_, wp.hgt_, cbaircraft_.get_platform_azh(), cbaircraft_.get_speed());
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

        // cbaircraft_.append_polygon_waypoint(wp.lon_, wp.lat_, wp.hgt_);
    }

    {
        // std::vector<double> params;
        // params.push_back(117.94032759693468);
        // params.push_back(25.900514827510182);
        // params.push_back(200.0);
        // params.push_back(50.0);
        // cbaircraft_.shiftMode(0, params, false);
    }

}

void iagnt_dynamics_carrier_based_aircraft::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_carrier_based_aircraft::step(double &lon,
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

    cbaircraft_.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);

    this->agent()->set_speed(cbaircraft_.get_speed());

    // qDebug() << "position: " << lon << ", " << lat << ", " << hgt << ", speed: " << this->agent()->speed();
    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;

}

void iagnt_dynamics_carrier_based_aircraft::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_carrier_based_aircraft::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_carrier_based_aircraft::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_carrier_based_aircraft::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_carrier_based_aircraft::quit()
{
}

QList<int> iagnt_dynamics_carrier_based_aircraft::get_modes() const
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

bool iagnt_dynamics_carrier_based_aircraft::prepare_mode(int mode, QJsonObject pjo)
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
        auto ret = cbaircraft_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_carrier_based_aircraft::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_carrier_based_aircraft::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_carrier_based_aircraft::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_carrier_based_aircraft::get_current_mode()
{
    return cbaircraft_.getMode();
}
