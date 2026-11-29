#ifndef PATHPLANNERINTERFACE_H
#define PATHPLANNERINTERFACE_H

#include "PathPlannerBase.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT PathPlannerInterface {

public:

    virtual iagnt::PathPlannerBase* create_plugin(QObject* parent) = 0;
    virtual ~PathPlannerInterface() {}

};

}

Q_DECLARE_INTERFACE(iagnt::PathPlannerInterface, "iagnt.pathplanner.interface")



#endif // PATHPLANNERINTERFACE_H
