#include "PathPlannerFactory.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"
#include "PathPlannerBase.h"
#include "PathPlannerInterface.h"
#include "PathPlanner.h"

namespace iagnt {

PathPlannerFactory::PathPlannerFactory(QObject *parent)
    : QObject(nullptr)
{

}

PathPlannerBase *PathPlannerFactory::build_pathplanner_or_null(const QString &plugin_full_name,
                                                               iagnt::Instagent *agent,
                                                               QObject *parent)
{
    auto pathplanner = iagnt::PathPlanner::get(plugin_full_name, nullptr);
    if (!pathplanner) {
        // throw exception
        throw std::runtime_error("Failed Instantiate dynamics plugin: " + plugin_full_name.toStdString());
    }
    // Agent object should be set immediately!
    pathplanner->bind_agent(agent);
    return pathplanner;
}


}

