#ifndef LINEARTRANSITIONMANAGER_H
#define LINEARTRANSITIONMANAGER_H

#include "instagent_export_globals.h"
#include "TransitionManagerBase.h"

namespace iagnt {

class LinearMissionManager;
class INSTAGENT_EXPORT LinearTransitionManager : public TransitionManagerBase
{
    Q_OBJECT
public:

    explicit LinearTransitionManager(QObject* parent);
    virtual ~LinearTransitionManager();
private:

//    LinearMissionManager* parent_ = nullptr;

};

}

#endif // LINEARTRANSITIONMANAGER_H
