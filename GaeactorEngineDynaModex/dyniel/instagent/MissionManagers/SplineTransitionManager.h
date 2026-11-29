#ifndef SPLINETRANSITIONMANAGER_H
#define SPLINETRANSITIONMANAGER_H

#include "instagent_export_globals.h"
#include "TransitionManagerBase.h"

namespace iagnt {

class MissionManagerBase;
class SplineMissionManager;
class INSTAGENT_EXPORT SplineTransitionManager : public TransitionManagerBase
{
    Q_OBJECT
public:

    explicit SplineTransitionManager(QObject* parent);

private:


};


}



#endif // SPLINETRANSITIONMANAGER_H
