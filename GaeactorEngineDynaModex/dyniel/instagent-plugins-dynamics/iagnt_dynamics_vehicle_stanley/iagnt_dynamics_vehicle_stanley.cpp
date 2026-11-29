#include "iagnt_dynamics_vehicle_stanley.h"
#include "MissionManagers/VehicleStanleyPursuitMissionManager.h"
#include "InstagentGlobals.h"
#include "InstagentStopCondition.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_vehicle_stanley::iagnt_dynamics_vehicle_stanley(QObject *parent)
    : iagnt::DynamicsBase(parent)
    , vehicle_stanley_pursuit_mission_manager_(new iagnt::VehicleStanleyPursuitMissionManager(this, nullptr))
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_vehicle_stanley::~iagnt_dynamics_vehicle_stanley()
{
    if(vehicle_stanley_pursuit_mission_manager_)
    {
        vehicle_stanley_pursuit_mission_manager_->deleteLater();
    }
}

iagnt::DynamicsBase *iagnt_dynamics_vehicle_stanley::create_plugin(QObject *parent)
{
    iagnt_dynamics_vehicle_stanley* t(new iagnt_dynamics_vehicle_stanley(parent));
    return t;
}

void iagnt_dynamics_vehicle_stanley::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_vehicle_stanley::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_vehicle_stanley::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_vehicle_stanley::build_runtime_last_tangent_waypoints()
{
    return this->vehicle_stanley_pursuit_mission_manager_->last_tangent_wps();
}

void iagnt_dynamics_vehicle_stanley::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    iagnt::InstagentKeys c;
    bool ok = false;
    vehicle_stanley_pursuit_mission_manager_->major_course(ok)->reset();
    vehicle_stanley_pursuit_mission_manager_->major_course(ok)->clear();

    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);
        vehicle_stanley_pursuit_mission_manager_->major_course(ok)->append_waypoint(wp);
    }
    vehicle_stanley_pursuit_mission_manager_->major_course(ok)->set_waypoint_size(wpja.size());

    this->wpkjo_ = wpkjo;
}

QJsonObject iagnt_dynamics_vehicle_stanley::build_runtime_last_targeting_waypoints(const double tgtlon, const double tgtlat, const double tgthgt, const int tgtref)
{
    return this->vehicle_stanley_pursuit_mission_manager_->last_wps(tgtlon, tgtlat, tgthgt, tgtref);
}

void iagnt_dynamics_vehicle_stanley::prepare(QStringList &errors)
{
    vehicle_stanley_pursuit_mission_manager_->prepare(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_vehicle_stanley::step(double &lon,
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

    vehicle_stanley_pursuit_mission_manager_->reset_total_distance_if_using_closed_loop();

    if (dt > 1.0) {
        auto cycles = static_cast<int>(dt / 1.0);
        for (auto icyc = 0; icyc < cycles; ++icyc) {
            vehicle_stanley_pursuit_mission_manager_->step(1.0,
                                                           lon,
                                                           lat,
                                                           hgt,
                                                           ref,
                                                           roll,
                                                           pitch,
                                                           azimuth);
        }
        auto cycles_residual = fmod(dt, 1.0);
        if (cycles_residual > 0.1 && cycles_residual < 1.0) {
            vehicle_stanley_pursuit_mission_manager_->step(cycles_residual,
                                                           lon,
                                                           lat,
                                                           hgt,
                                                           ref,
                                                           roll,
                                                           pitch,
                                                           azimuth);
        }
    } else {
        vehicle_stanley_pursuit_mission_manager_->step(dt,
                                                       lon,
                                                       lat,
                                                       hgt,
                                                       ref,
                                                       roll,
                                                       pitch,
                                                       azimuth);
    }


}

void iagnt_dynamics_vehicle_stanley::position(double &lon, double &lat, double &hgt, int &ref)
{
    vehicle_stanley_pursuit_mission_manager_->position(lon,
                                                       lat,
                                                       hgt,
                                                       ref);
}

void iagnt_dynamics_vehicle_stanley::attitude(double &roll, double &pitch, double &azimuth)
{
    vehicle_stanley_pursuit_mission_manager_->attitude(roll,
                                                       pitch,
                                                       azimuth);
}

void iagnt_dynamics_vehicle_stanley::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    vehicle_stanley_pursuit_mission_manager_->prev_position(lon,
                                                       lat,
                                                       hgt,
                                                       ref);
}

void iagnt_dynamics_vehicle_stanley::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    vehicle_stanley_pursuit_mission_manager_->prev_attitude(roll,
                                                       pitch,
                                                       azimuth);
}

void iagnt_dynamics_vehicle_stanley::quit()
{
    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}


iagnt::AgentDynamicsWorkingStatus iagnt_dynamics_vehicle_stanley::working_status()
{
    if (this->vehicle_stanley_pursuit_mission_manager_->is_overshot()
        &&
        this->agent()->stop_cond()->type() == iagnt::AgentStoppingCourseEnd) {
        return iagnt::AgentDynamicsWorkingExited;// no more physically stepping time intervals
    } else {
        if(this->vehicle_stanley_pursuit_mission_manager_->is_valid())
        {
            return iagnt::AgentDynamicsWorkingRunning;
        }
        return iagnt::AgentDynamicsWorkingInValid;
    }
}

bool iagnt_dynamics_vehicle_stanley::prepare_mode(int mode, QJsonObject pjo)
{
    this->vehicle_stanley_pursuit_mission_manager_->set_course(mode, pjo);
    this->vehicle_stanley_pursuit_mission_manager_->prepare_course(mode);
    return true;
}

QList<int> iagnt_dynamics_vehicle_stanley::get_modes() const
{
    return this->vehicle_stanley_pursuit_mission_manager_->get_course_indices();
}

int iagnt_dynamics_vehicle_stanley::get_mode_default() const
{
    return this->vehicle_stanley_pursuit_mission_manager_->major_course_index();
}

bool iagnt_dynamics_vehicle_stanley::shift_mode(int mode)
{
    this->vehicle_stanley_pursuit_mission_manager_->init_transit(mode);
    return true;
}
