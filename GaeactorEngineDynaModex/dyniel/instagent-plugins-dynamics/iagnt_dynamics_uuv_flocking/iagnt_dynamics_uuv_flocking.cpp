#include "iagnt_dynamics_uuv_flocking.h"
#include "InstagentWaypointPack.h"
#include "InstagentVariablePool.h"
#include "UUVUtilities.h"

iagnt_dynamics_uuv_flocking::iagnt_dynamics_uuv_flocking(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_uuv_flocking::~iagnt_dynamics_uuv_flocking()
{
}

iagnt::DynamicsBase *iagnt_dynamics_uuv_flocking::create_plugin(QObject *parent)
{
    iagnt_dynamics_uuv_flocking* t(new iagnt_dynamics_uuv_flocking(parent));
    return t;
}

void iagnt_dynamics_uuv_flocking::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_uuv_flocking::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();

    this->ldrAcceleration_ = dynSettings["ldrAcceleration"].toString();
    this->ldrSpeed_ = dynSettings["ldrSpeed"].toString();
    this->ldrLocation_ = dynSettings["ldrLocation"].toString();
    this->ldrAzimuth_ = dynSettings["ldrAzimuth"].toString();
    this->ldrAzimuthSpeed_ = dynSettings["ldrAzimuthSpeed"].toString();
    this->formOffsetX_ = dynSettings["formOffsetX"].toString();
    this->formOffsetY_ = dynSettings["formOffsetY"].toString();
    this->formOffsetZ_ = dynSettings["formOffsetZ"].toString();
}

void iagnt_dynamics_uuv_flocking::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_uuv_flocking::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_uuv_flocking::update_runtime_major_waypoints(const QJsonObject &wpkjo)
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

    }

    flock_num = 1;
    m_uuv_flocking.init(flock_num);

}

void iagnt_dynamics_uuv_flocking::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_uuv_flocking::step(double &lon,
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

    auto error = true;

    double ldr_acceleration = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrAcceleration_, ldr_acceleration);
    double ldr_speed = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrSpeed_, ldr_speed);

    double ldr_lon = 120.0;
    double ldr_lat = 20.0;
    double ldr_alt = 0.0;
    int ldr_ref = 0;
    double ts = 0.0;
    error = error && this->agent()->varpool()->get_var_data_location(this->ldrLocation_,
                                                                      ldr_lon,
                                                                      ldr_lat,
                                                                      ldr_alt,
                                                                      ldr_ref,
                                                                      ts);

    if (!error) {
        std::cout << "Leader Parameters are not defined or badly configured." << std::endl;
    }

    if(m_origin_lat == 0 && m_origin_lon == 0){
        m_origin_lat = ldr_lat;
        m_origin_lon = ldr_lon;
        double x=0,y=0;
        UUVUtilities::lonlat2xy(current_lon_, current_lat_, m_origin_lon, m_origin_lat, x, y);
        arma::mat fposition(2, 1);
        fposition(0,0) = x;
        fposition(1,0) = y;
        m_uuv_flocking.init_first_position(fposition);
    }
    static int idx = 0;
    {
        double x,y;
        UUVUtilities::lonlat2xy(ldr_lon, ldr_lat, m_origin_lon, m_origin_lat, x, y);
        m_uuv_flocking.update_center_position(x, y);

        m_uuv_flocking.step(idx);

        for(int i = 0; i < flock_num; ++i){
            arma::vec position = m_uuv_flocking.get_target_position(i);
            UUVUtilities::xy2lonlat(position(0), position(1), m_origin_lon, m_origin_lat, lon, lat);
            // std::cout << "speed: " << this->agent()->speed();
            this->agent()->set_speed(m_uuv_flocking.get_target_speed(i));
            azimuth = position(2);
        }
    }
    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;

    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    //    some_model.step(dt, lon, lat, hgt, ref, roll, pitch, yawt, azimuth);
    //    this->agent()->set_speed(some_model.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_uuv_flocking::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_uuv_flocking::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_uuv_flocking::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_uuv_flocking::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_uuv_flocking::quit()
{
}


QList<int> iagnt_dynamics_uuv_flocking::get_modes() const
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

bool iagnt_dynamics_uuv_flocking::prepare_mode(int mode, QJsonObject pjo)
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
        auto ret = 0;  // <some-model>.shiftMode(mode, params, immd); // cbaircraft_.shiftMode(mode, params, immd);
        return ret == 0;
    } else {
        return false;
    }
}

bool iagnt_dynamics_uuv_flocking::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_uuv_flocking::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_uuv_flocking::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_uuv_flocking::get_current_mode()
{
    return 0;//<some-model>.getMode(); // ;cbaircraft_.getMode();
}
