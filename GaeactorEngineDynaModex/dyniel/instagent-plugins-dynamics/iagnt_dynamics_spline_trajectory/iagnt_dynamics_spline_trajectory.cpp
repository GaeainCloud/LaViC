#include "iagnt_dynamics_spline_trajectory.h"
#include "MissionManagers/SplineMissionManager.h"
#include "InstagentGlobals.h"
#include "InstagentStopCondition.h"
#include "InstagentWaypointPack.h"
#include <iomanip>

iagnt_dynamics_spline_trajectory::iagnt_dynamics_spline_trajectory(QObject *parent)
    : iagnt::DynamicsBase(parent)
    , mission_manager_(new iagnt::SplineMissionManager(this,nullptr))
{
    this->load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_spline_trajectory::~iagnt_dynamics_spline_trajectory()
{
    if(mission_manager_)
    {
        mission_manager_->deleteLater();
    }
}

iagnt::DynamicsBase *iagnt_dynamics_spline_trajectory::create_plugin(QObject *parent)
{
    iagnt_dynamics_spline_trajectory* t(new iagnt_dynamics_spline_trajectory(parent));
    return t;
}

void iagnt_dynamics_spline_trajectory::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_spline_trajectory::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_spline_trajectory::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_spline_trajectory::build_runtime_last_tangent_waypoints()
{
    return this->mission_manager_->last_tangent_wps();
}

void iagnt_dynamics_spline_trajectory::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    iagnt::InstagentKeys c;
    bool ok = false;
    mission_manager_->major_course(ok)->reset();
    mission_manager_->major_course(ok)->clear();

    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    int isize = wpja.size();
    mission_manager_->major_course(ok)->alloc_waypoint_size(isize);
    for (auto j = 0; j < isize; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);

        if (use_correction) {
            // 使用修正量
            iagnt::DynamicsBase::apply_position_correction(wp, lon_corr, lat_corr, hgt_corr);
        }

        mission_manager_->major_course(ok)->append_waypoint(wp);
    }
    mission_manager_->major_course(ok)->set_waypoint_size(wpja.size());

    this->wpkjo_ = wpkjo;
}

QJsonObject iagnt_dynamics_spline_trajectory::build_runtime_last_targeting_waypoints(const double tgtlon, const double tgtlat, const double tgthgt, const int tgtref)
{
    return this->mission_manager_->last_wps(tgtlon, tgtlat, tgthgt, tgtref);
}

void iagnt_dynamics_spline_trajectory::prepare(QStringList &errors)
{
    mission_manager_->prepare(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_spline_trajectory::step(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }

    mission_manager_->reset_total_distance_if_using_closed_loop();

    mission_manager_->step(dt,
                           lon,
                           lat,
                           hgt,
                           ref,
                           roll,
                           pitch,
                           azimuth);

    auto ok = false;
    auto cur_dist = mission_manager_->current_total_distance(ok);
    if (ok) {
        this->update_current_total_distance(cur_dist);
    }

    auto sum_dist = mission_manager_->summary_total_distance(ok);
    if (ok) {
        this->update_summary_total_distance(sum_dist);
    }

    //20231009 lj add
    this->roll_prev_ = roll;
    this->pitch_prev_ = pitch;
    this->azimuth_prev_ = azimuth;
}

void iagnt_dynamics_spline_trajectory::prestep(const double predicted_dist, quint32 nstp)
{
    if (nstp < 3) {
        nstp = 3;
    }
    if (!this->agent()) {
        return;
    }

    const auto v = this->agent()->speed();
    if (fabs(v) < EPSILON_12)
    {
        return;
    } else {
        auto ok = false;
        auto s = mission_manager_->current_total_distance(ok);
        auto ss = mission_manager_->summary_total_distance(ok);

        //10m/s 的时候显示指定距离，按10m/s 的倍数变化
        double vs = 1.0;
        if(v <= 10)
        {
            vs = (v / 10);
            vs = vs < 0.5 ? 0.5 : vs;
        }
        else
        {
            vs = 1 + (v/100);
            vs = vs > 2.5 ? 2.5 : vs;
        }
        double predicted_dist_valid = vs * predicted_dist;
        //剩余距离
        auto dist = (ss - s);

        //到路径结束终止
        if(dist > 0 && predicted_dist > dist)
        {
            predicted_dist_valid = dist < 3.0 ? 3.0 : dist;
        }
        auto predicted_ds = predicted_dist_valid / nstp;
        this->agent()->update_prestep_waypoint_size(nstp);
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;
        for (auto ti = 0; ti < nstp; ++ti) {
            auto si = s + ti * predicted_ds;
            mission_manager_->prestep(si,
                                      lon,
                                      lat,
                                      hgt,
                                      ref);
            if (this->agent()) {
                this->agent()->update_prestep_waypoint(ti, lon, lat, hgt, ref);
            }
        }
//        if (this->agent()) {
//            const auto wps = this->agent()->prestep_waypoints();
//            const auto nwps = this->agent()->prestep_waypoints_valid_size();
//            std::cout << "---------------prestep---------------" << std::endl;
//            for (auto iwp = 0; iwp < nwps; ++iwp) {
//                auto wp = wps.at(iwp);
//                std::cout << std::setprecision(11)
//                          << "@t" << t << ":" << wp(0) << "/" << wp(1) << "/" << wp(2) << "/" << wp(3) << std::endl;
//            }
//        }

    }

}

void iagnt_dynamics_spline_trajectory::position(double &lon, double &lat, double &hgt, int &ref)
{
    mission_manager_->position(lon,
                               lat,
                               hgt,
                               ref);
}

void iagnt_dynamics_spline_trajectory::attitude(double &roll, double &pitch, double &azimuth)
{
    mission_manager_->attitude(roll,
                               pitch,
                               azimuth);

    //20231009 lj add
#if 1
    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
#else
//    this->roll_prev_ = roll;
//    this->pitch_prev_ = pitch;
//    this->azimuth_prev_ = azimuth;
#endif
}

void iagnt_dynamics_spline_trajectory::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    mission_manager_->prev_position(lon,
                               lat,
                               hgt,
                               ref);
}

void iagnt_dynamics_spline_trajectory::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    mission_manager_->prev_attitude(roll,
                               pitch,
                               azimuth);
}

void iagnt_dynamics_spline_trajectory::quit()
{
    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}

iagnt::AgentDynamicsWorkingStatus iagnt_dynamics_spline_trajectory::working_status()
{
    if (this->mission_manager_->is_overshot() && this->agent()->stop_cond()->type() == iagnt::AgentStoppingCourseEnd) {
        return iagnt::AgentDynamicsWorkingExited;// no more physically stepping time intervals
    } else {
        if(this->mission_manager_->is_valid())
        {
            return iagnt::AgentDynamicsWorkingRunning;
        }
        return iagnt::AgentDynamicsWorkingInValid;

    }
}

bool iagnt_dynamics_spline_trajectory::prepare_mode(int mode, QJsonObject pjo)
{
    this->mission_manager_->set_course(mode, pjo);
    this->mission_manager_->prepare_course(mode);
    return true;
}

QList<int> iagnt_dynamics_spline_trajectory::get_modes() const
{
    return this->mission_manager_->get_course_indices();
}

int iagnt_dynamics_spline_trajectory::get_mode_default() const
{
    return this->mission_manager_->major_course_index();
}

bool iagnt_dynamics_spline_trajectory::shift_mode(int mode)
{
    this->mission_manager_->init_transit(mode);
    return true;
}
