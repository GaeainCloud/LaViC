#ifndef DYNAMICSGLOBALS_H
#define DYNAMICSGLOBALS_H

#include <QString>

namespace iagnt {

//const QString default_immobility_dynamics_signature = "ImmobilityDynamicsDefault";
//const QString default_mission_dyanmics_signature      = "MissionDynamicsDefault";
//const QString default_navigation_dynamics_signature = "NavigationDynamicsDefault";
//const QString default_freelance_dynamics_signature = "FreelanceDynamicsDefault";

enum DynamicsCategory {

    DynamicsCategoryNoPosition = 0,

    DynamicsCategoryLocatable = 1,
    DynamicsCategoryMissionable = 2,
    DynamicsCategoryNavigatable = 3,
    DynamicsCategoryFreeLanceable = 4

};

enum AgentLifeSpan {

    AgentLifeSpanWorking = 1,
    AgentLifeSpanExited  = 2,
    AgentLifeSpanInValid  = 3

};

enum AgentDynamicsWorkingStatus {

    AgentDynamicsWorkingRunning = 1,
    AgentDynamicsWorkingExited  = 2,
    AgentDynamicsWorkingInValid = 3

};

//enum DynamicsTypes {

//    DynamicsTypeUndefined = 0,

//    DynamicsTypeImmobility = 10,
//    DynamicsTypeProvNav = 20,
//    DynamicsTypeSplineTrajectory = 30,

//    DynamicsTypeDestroyed = 999999

//};

enum NavigationReturnType {

    NavigationReturnUndefined = -1,
    NavigationReturnIteratedGracefully = 0,
    NavigationReturnByExceedMaxOverload = 1,
    NavigationReturnByCloseEnough = 2,
    NavigationReturnByPursuerAlmostFreezed = 3

};

}


#endif // DYNAMICSGLOBALS_H
