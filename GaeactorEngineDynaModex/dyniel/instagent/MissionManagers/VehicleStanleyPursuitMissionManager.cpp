#include "VehicleStanleyPursuitMissionManager.h"
#include "LinearTransitionManager.h"
#include "InstagentWaypointPack.h"
#include "LinearTransitionManager.h"
#include "VehicleStanleyPursuitTaskPackage.h"
#include "InstagentGlobals.h"

namespace iagnt {
VehicleStanleyPursuitMissionManager::VehicleStanleyPursuitMissionManager(DynamicsBase* dynamics, QObject *parent)
    : MissionManagerBase{dynamics, parent}
{
    transition_manager_ = new LinearTransitionManager(parent);
    this->courses_.clear();
    this->courses_.insert(major_course_index_, new iagnt::VehicleStanleyPursuitTaskPackage(nullptr));
}

VehicleStanleyPursuitMissionManager::~VehicleStanleyPursuitMissionManager()
{
    if(transition_manager_)
    {
        transition_manager_->deleteLater();
    }
    DELETELATER_CONTAINER_MAP(this->courses_)
}

void VehicleStanleyPursuitMissionManager::set_course(const int &index, const QJsonObject &wpkjo)
{
    iagnt::InstagentKeys c;
    //    auto wpja = wpkjo.value(c.key_waypoints).toArray();
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    // remove the index
    if (this->has_course(index)) {
        this->courses_.remove(index);
    }
    // init the TaskPackage
    this->courses_.insert(index, new iagnt::VehicleStanleyPursuitTaskPackage(nullptr));

    // update the waypoints in course
    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);
        this->courses_[index]->append_waypoint(wp);
    }
    this->courses_[index]->set_waypoint_size(wpja.size());
}

void VehicleStanleyPursuitMissionManager::set_course(const int &index, const QList<arma::vec5> &wps)
{
    this->courses_.insert(index, new iagnt::VehicleStanleyPursuitTaskPackage(nullptr));
    for (auto j = 0, nj = wps.size(); j < nj; ++j) {
        iagnt::InstagentWaypointEx wp;
        wp.from_arma(wps.at(j));
        this->courses_[index]->append_waypoint(wp);
    }
    this->courses_[index]->set_waypoint_size(wps.size());
}

void VehicleStanleyPursuitMissionManager::reset_total_distance_if_using_closed_loop()
{
    auto ok = false;
    auto crs = this->current_course(ok);
    if (ok && crs->waypoint_size() > 1 && crs->overshoot() && crs->is_head_tail_connected()) {
        crs->set_current_totals(0.0);
    }
}

}
