#include "SplineTransitionManager.h"
#include "SplineMissionManager.h"
#include "SplineTaskPackage.h"
#include "InstagentCommon.h"
#include "InstagentUtilities.h"

namespace iagnt {

SplineTransitionManager::SplineTransitionManager(QObject *parent)
    : TransitionManagerBase(new iagnt::SplineTaskPackage(parent), parent)
{

}

}
