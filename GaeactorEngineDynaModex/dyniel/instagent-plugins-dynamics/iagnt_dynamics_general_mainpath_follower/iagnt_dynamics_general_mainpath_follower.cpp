#include "iagnt_dynamics_general_mainpath_follower.h"
#include "InstagentWaypointPack.h"
#include "InstagentVariablePool.h"

iagnt_dynamics_general_mainpath_follower::iagnt_dynamics_general_mainpath_follower(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_general_mainpath_follower::~iagnt_dynamics_general_mainpath_follower()
{
}

iagnt::DynamicsBase *iagnt_dynamics_general_mainpath_follower::create_plugin(QObject *parent)
{
    iagnt_dynamics_general_mainpath_follower *t(new iagnt_dynamics_general_mainpath_follower(parent));
    return t;
}

void iagnt_dynamics_general_mainpath_follower::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_general_mainpath_follower::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();

    /**
     *
     *  "dynSettings": {
     *      "ldrAcceleration": "ldrAcceleration",
     *      "ldrSpeed": "ldrSpeed",
     *      "ldrLocation": "ldrLocation",
     *      "ldrAzimuth": "ldrAzimuth",
     *      "ldrAzimuthSpeed": "ldrAzimuthSpeed",
     *      "formOffsetX" : "formOffsetX",
     *      "formOffsetY" : "formOffsetY",
     *      "formOffsetZ" : "formOffsetZ",
     *      "V_max" : 270.0,
            "V_min" : 200.0,
            "a_max" : 3,
            "omega_max" : 0.052,
            "d_slow" : 5000.0
     *  }
     *
     */
    this->ldrAcceleration_ = dynSettings["ldrAcceleration"].toString();
    this->ldrSpeed_ = dynSettings["ldrSpeed"].toString();
    this->ldrLocation_ = dynSettings["ldrLocation"].toString();
    this->ldrAzimuth_ = dynSettings["ldrAzimuth"].toString();
    this->ldrAzimuthSpeed_ = dynSettings["ldrAzimuthSpeed"].toString();
    this->formOffsetX_ = dynSettings["formOffsetX"].toString();
    this->formOffsetY_ = dynSettings["formOffsetY"].toString();
    this->formOffsetZ_ = dynSettings["formOffsetZ"].toString();

    //
    auto vmax = dynSettings["V_max"].toDouble(290.0);
    auto vmin = dynSettings["V_min"].toDouble(200.0);
    auto amax = dynSettings["a_max"].toDouble(3.0);
    auto omega_max = dynSettings["omega_max"].toDouble(0.52);
    auto d_slow = dynSettings["d_slow"].toDouble(5000.0);

    this->follower_.config(vmax, vmin, amax, omega_max, d_slow);
}

void iagnt_dynamics_general_mainpath_follower::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_general_mainpath_follower::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_general_mainpath_follower::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    Q_UNUSED(wpkjo);
    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    if (wpja.size() > 0) {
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

        this->follower_.init(this->current_lon_,
                             this->current_lat_,
                             this->current_hgt_,
                             this->current_ref_,
                             this->current_roll_,
                             this->current_pitch_,
                             this->current_azimuth_,
                             wp.speed_,
                             0.0,
                             0.0);

    }

}

void iagnt_dynamics_general_mainpath_follower::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_general_mainpath_follower::step(double &lon,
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

    auto error = true;

    double ldr_acceleration = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrAcceleration_, ldr_acceleration);
    double ldr_speed = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrSpeed_, ldr_speed);

    double ldr_lon = 0.0;
    double ldr_lat = 0.0;
    double ldr_alt = 0.0;
    int ldr_ref = 0;
    double ts = 0.0;
    error = error && this->agent()->varpool()->get_var_data_location(this->ldrLocation_,
                                                                      ldr_lon,
                                                                      ldr_lat,
                                                                      ldr_alt,
                                                                      ldr_ref,
                                                                      ts);

//    std::cout<<" ldr_lon "<<ldr_lon<<" ldr_lat "<<ldr_lat<<" ldr_alt "<<ldr_alt<<" ldr_ref "<<ldr_ref<<"\n";

    double ldr_az = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrAzimuth_, ldr_az);
    double ldr_azspd = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->ldrAzimuthSpeed_, ldr_azspd);
    double ldr_formOffsetX = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->formOffsetX_, ldr_formOffsetX);
    double ldr_formOffsetY = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->formOffsetY_, ldr_formOffsetY);
    double ldr_formOffsetZ = 0.0;
    error = error && this->agent()->varpool()->get_var_data<double>(this->formOffsetZ_, ldr_formOffsetZ);

    if (!error) {
        std::cout << "Leader Parameters are not defined or badly configured." << std::endl;
    }

    // update the follower
    this->follower_.update_leader(dt,
                                  ldr_lon, 
                                  ldr_lat, 
                                  ldr_alt, 
                                  ldr_ref,
                                  roll,
                                  pitch,
                                  ldr_az,
                                  ldr_speed,
                                  ldr_acceleration,
                                  ldr_azspd,
                                  ldr_formOffsetX,
                                  ldr_formOffsetY,
                                  ldr_formOffsetZ);

    // step the follower
    this->follower_.step(dt, lon, lat, hgt, ref, roll, pitch, azimuth);
    this->agent()->set_speed(follower_.speed());

    // save the previous state
    this->prev_lon_ = this->current_lon_;
    this->prev_lat_ = this->current_lat_;
    this->prev_hgt_ = this->current_hgt_;
    this->prev_ref_ = this->current_ref_;
    this->prev_roll_ = this->current_roll_;
    this->prev_pitch_ = this->current_pitch_;
    this->prev_azimuth_ = this->current_azimuth_;

    // save the current state
    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;
    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_general_mainpath_follower::position(double &lon,
                                                        double &lat,
                                                        double &hgt,
                                                        int &ref)
{
    lon = this->follower_.lon();
    lat = this->follower_.lat();
    hgt = this->follower_.hgt();
    ref = this->follower_.ref();
}

void iagnt_dynamics_general_mainpath_follower::attitude(double &roll,
                                                        double &pitch,
                                                        double &azimuth)
{
    roll = this->follower_.roll();
    pitch = this->follower_.pitch();
    azimuth = this->follower_.azimuth();
}

void iagnt_dynamics_general_mainpath_follower::prev_position(double &lon,
                                                             double &lat,
                                                             double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_general_mainpath_follower::prev_attitude(double &roll,
                                                             double &pitch,
                                                             double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_general_mainpath_follower::quit()
{
}
