#include "iagnt_dynamics_aircraft_pushback.h"
#include "InstagentWaypointPack.h"

#include "AircraftPushBackPlanner.h"
#include "DynamicsExtra/common/common_util/param.h"

iagnt_dynamics_aircraft_pushback::iagnt_dynamics_aircraft_pushback(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_aircraft_pushback::~iagnt_dynamics_aircraft_pushback()
{
}

iagnt::DynamicsBase *iagnt_dynamics_aircraft_pushback::create_plugin(QObject *parent)
{
    iagnt_dynamics_aircraft_pushback* t(new iagnt_dynamics_aircraft_pushback(parent));
    return t;
}

void iagnt_dynamics_aircraft_pushback::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_aircraft_pushback::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    {
        // test
        double sx = 15.0;
        double sy = 15.0;
        double sphi = PI_2;
        double sphi1 = PI_2;
        double ex = 70.0;
        double ey = 85.0;
        double ephi = 0;
        double ephi1 = 0;

        std::vector<std::vector<common::math::Vec2d>> obstaclesList;

        std::vector<common::math::Vec2d> obstacles1, obstacles2, obstacles3,
            obstacles4, obstacles5, obstacles6;

        obstacles1.emplace_back(0, 0);
        obstacles1.emplace_back(0, 100);
        obstaclesList.emplace_back(obstacles1);

        obstacles2.emplace_back(0, 100);
        obstacles2.emplace_back(100, 100);
        obstaclesList.emplace_back(obstacles2);

        obstacles3.emplace_back(100, 100);
        obstacles3.emplace_back(100, 70);
        obstaclesList.emplace_back(obstacles3);

        obstacles4.emplace_back(100, 70);
        obstacles4.emplace_back(30, 70);
        obstaclesList.emplace_back(obstacles4);

        obstacles5.emplace_back(30, 70);
        obstacles5.emplace_back(30, 0);
        obstaclesList.emplace_back(obstacles5);

        obstacles6.emplace_back(30, 0);
        obstacles6.emplace_back(0, 0);
        obstaclesList.emplace_back(obstacles6);

        std::vector<double> xs, ys, obs_x, obs_y;

        std::vector<Point> traj;

        HybridAStarConfig config;
        config.is_aircraft_pushback_planner = true;
        AircraftPushBackPlanner::AircraftPushBackPlanner palnner(config);

        auto start = std::chrono::high_resolution_clock::now();
        bool find = palnner.PlanTrajectory(sx, sy, sphi, sphi1, ex, ey, ephi, ephi1,
                                           obstaclesList, traj);

        auto end = std::chrono::high_resolution_clock::now();

        auto duration =
            std::chrono::duration_cast<std::chrono::seconds>(end - start);

        std::cout << "Function ran in " << duration.count() << " seconds.";
    }

}

void iagnt_dynamics_aircraft_pushback::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_aircraft_pushback::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_aircraft_pushback::update_runtime_major_waypoints(const QJsonObject &wpkjo)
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

    }

}

void iagnt_dynamics_aircraft_pushback::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_aircraft_pushback::step(double &lon,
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
//    this->agent()->set_speed(some_model.get_speed());

    this->current_lon_ = lon;
    this->current_lat_ = lat;
    this->current_hgt_ = hgt;
    this->current_ref_ = ref;

    this->current_roll_ = roll;
    this->current_pitch_ = pitch;
    this->current_azimuth_ = azimuth;
}

void iagnt_dynamics_aircraft_pushback::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->current_lon_;
    lat = this->current_lat_;
    hgt = this->current_hgt_;
    ref = this->current_ref_;
}

void iagnt_dynamics_aircraft_pushback::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->current_roll_;
    pitch = this->current_pitch_;
    azimuth = this->current_azimuth_;
}


void iagnt_dynamics_aircraft_pushback::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->prev_lon_;
    lat = this->prev_lat_;
    hgt = this->prev_hgt_;
    ref = this->prev_ref_;
}

void iagnt_dynamics_aircraft_pushback::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->prev_roll_;
    pitch = this->prev_pitch_;
    azimuth = this->prev_azimuth_;
}

void iagnt_dynamics_aircraft_pushback::quit()
{
}


QList<int> iagnt_dynamics_aircraft_pushback::get_modes() const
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

bool iagnt_dynamics_aircraft_pushback::prepare_mode(int mode, QJsonObject pjo)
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

bool iagnt_dynamics_aircraft_pushback::shift_mode(int mode)
{
    return true;
}

bool iagnt_dynamics_aircraft_pushback::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

QList<int> iagnt_dynamics_aircraft_pushback::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r = get_modes();
    mode_details = mode_settings_ja_;
    return r;
}

int iagnt_dynamics_aircraft_pushback::get_current_mode()
{
    return 0;//<some-model>.getMode(); // ;cbaircraft_.getMode();
}
