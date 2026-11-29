#include "iagnt_dynamics_vehicle_simple.h"
#include "InstagentWaypointPack.h"
#include "MissionManagers/LinearMissionManager.h"
#include "VehicleUtilities.h"
#include "DemCalculator.h"

iagnt_dynamics_vehicle_simple::iagnt_dynamics_vehicle_simple(QObject *parent)
    : iagnt::DynamicsBase(parent)
    // , linear_mission_manager_(new iagnt::LinearMissionManager(this, nullptr))
{
    load_config_from_json(this->native_plugin_name_);
    m_vehicle_init = false;
}

iagnt_dynamics_vehicle_simple::~iagnt_dynamics_vehicle_simple()
{
}

iagnt::DynamicsBase *iagnt_dynamics_vehicle_simple::create_plugin(QObject *parent)
{
    iagnt_dynamics_vehicle_simple* t(new iagnt_dynamics_vehicle_simple(parent));
    return t;
}

void iagnt_dynamics_vehicle_simple::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_vehicle_simple::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    m_vehicle.init_vehicle(10, 0.5);

#if defined(_MSC_VER) || defined(WIN64) || defined(_WIN64) || defined(__WIN64__) || defined(WIN32) || defined(_WIN32) || defined(__WIN32__) || defined(__NT__)
    DemCalculator::init_demservice_elevation_path("E:/Gaea/bin/win64/data/HGT");
#else
    DemCalculator::init_demservice_elevation_path("/home/lavic/core/serviceData/data/HGT");
#endif
}

void iagnt_dynamics_vehicle_simple::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_vehicle_simple::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_vehicle_simple::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    iagnt::InstagentKeys c;
    // bool ok = false;
    // linear_mission_manager_->major_course(ok)->reset();
    // linear_mission_manager_->major_course(ok)->clear();
    int isize = wpja.size();
    // linear_mission_manager_->major_course(ok)->alloc_waypoint_size(isize);
    double x = 0, y = 0;

    if(wpja.size() > 0){
        auto ori_wp_jo = wpja.at(0).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(ori_wp_jo);
        m_origin_lon = wp.lon_;
        m_origin_lat = wp.lat_;
        m_vehicle_init = true;
    }

    for (auto j = 0; j < isize; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);
        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }
        // linear_mission_manager_->major_course(ok)->append_waypoint(wp);
        // if(j == 0){
        //     m_origin_lon = wp.lon_;
        //     m_origin_lat = wp.lat_;
        // }
        VehicleUtilities::lonlat2xy(wp.lon_, wp.lat_, m_origin_lon, m_origin_lat, x, y);
        m_vehicle.append_vehicle_waypoint(x, y);
    }
    // linear_mission_manager_->major_course(ok)->set_waypoint_size(wpja.size());
    {
        // test
        // 121.288735794741, 25.117414777203393
        // 121.29104904794997, 25.117618667541265
        // 121.29342371496006, 25.118749325966377
        // 121.2948771749418, 25.11963901704587
        // 121.2959826233764, 25.120602841738815
        // 121.29667864646592, 25.12141837977164
        // 121.29794786504141, 25.12217830804046
        // 121.29925802615088, 25.122845558232726

        // 121.30126384251008, 25.12375746939864
        // 121.30143792922951, 25.1264569533966
        // 121.30127949440703, 25.12855237737044
        // 121.30128114584062, 25.131443485137964
        // 121.300363680477, 25.13135106580627
        // 121.30033518941497, 25.128479146379917

        // 121.30152742971086, 25.123545946415433
        // 121.30405144868894, 25.12252765895549
        // 121.30577696605349, 25.121689424548606
        // 121.30907856389484, 25.12185154907644
        // 121.3092230655576, 25.125456429522984
        // 121.30500299012948, 25.12579809430389
        // 121.30460700365802, 25.123209784007912
        // m_origin_lat = 25.123545946415433;
        // m_origin_lon = 121.30152742971086;
        // VehicleUtilities::lonlat2xy(121.30152742971086, 25.123545946415433, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.30405144868894, 25.12252765895549, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.30577696605349, 25.121689424548606, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.30907856389484, 25.12185154907644, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.3092230655576, 25.125456429522984, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.30500299012948, 25.12579809430389, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // VehicleUtilities::lonlat2xy(121.30460700365802, 25.123209784007912, m_origin_lon, m_origin_lat, x, y);
        // m_vehicle.append_vehicle_waypoint(x, y);
        // // VehicleUtilities::lonlat2xy(121.29925802615088, 25.122845558232726, m_origin_lon, m_origin_lat, x, y);
        // // m_vehicle.append_vehicle_waypoint(x, y);

        // m_vehicle.shiftMode(0, {}, false);
    }
    this->wpkjo_ = wpkjo;

}

void iagnt_dynamics_vehicle_simple::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_vehicle_simple::step(double &lon,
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

//    some_model.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
    double x, y, azh;
    m_vehicle.step(dt, x, y, azh);
    VehicleUtilities::xy2lonlat(x, y, m_origin_lon, m_origin_lat, lon, lat);
    azimuth = VehicleUtilities::radiansToDegrees(azh);
    // 输出海拔高ref = 0
    // 相对高ref = 1
    double hh = DemCalculator::get_elevation(lon, lat);
    hgt = hh;
    ref = 0;
    this->agent()->set_speed(m_vehicle.get_speed());
    // double x1,y1;
    // VehicleUtilities::lonlat2xy(this->prev_lon_, this->prev_lat_, lon, lat, x1, y1);
    // double delta_hgt = hgt - this->prev_hgt_;
    // double distance = sqrt(x1*x1 + y1*y1);
    // if(distance > 0){
    //     pitch = std::atan2(delta_hgt, distance) * 180.0 / arma::datum::pi;
    // }
    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_vehicle_simple::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_vehicle_simple::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_vehicle_simple::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_vehicle_simple::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_vehicle_simple::quit()
{
}


QList<int> iagnt_dynamics_vehicle_simple::get_modes() const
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

bool iagnt_dynamics_vehicle_simple::prepare_mode(int mode, QJsonObject pjo)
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
        // 121.30126384251008 25.12375746939864
        // 121.30143792922951 25.1264569533966
        // 121.30127949440703 25.12855237737044
        // 121.30128114584062 25.131443485137964
        // 121.300363680477 25.13135106580627
        // 121.30033518941497 25.128479146379917
        if(mode == 2){
            std::vector<double> convert_params;
            convert_params.resize(params.size());
            if(params.size() > 1 && params.size() % 2 == 0){
                if(!m_vehicle_init){
                    m_origin_lon = params[0];
                    m_origin_lat = params[1];
                    m_vehicle_init = true;
                }
                double x, y;
                for(int i = 0, si = params.size(); i < si; i+=2){
                    VehicleUtilities::lonlat2xy(params[i], params[i+1], m_origin_lon, m_origin_lat, x, y);
                    convert_params[i] = x;
                    convert_params[i+1] = y;
                }
            }
            m_vehicle.shiftMode(mode, convert_params, immd);
        } else {
            m_vehicle.shiftMode(mode, params, immd);
        }

        auto ret = 0;  // <some-model>.shiftMode(mode, params, immd); // cbaircraft_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_vehicle_simple::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_vehicle_simple::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_vehicle_simple::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_vehicle_simple::get_current_mode()
{
    return 0;//<some-model>.getMode(); // ;cbaircraft_.getMode();
}
