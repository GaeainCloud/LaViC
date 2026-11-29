#include "LinearTransitionManager.h"
#include "LinearMissionManager.h"
#include "LinearTaskPackage.h"

namespace iagnt {

iagnt::LinearTransitionManager::LinearTransitionManager(QObject *parent)
    : TransitionManagerBase(new iagnt::LinearTaskPackage(parent), nullptr)
{

}

LinearTransitionManager::~LinearTransitionManager()
{

}

}
