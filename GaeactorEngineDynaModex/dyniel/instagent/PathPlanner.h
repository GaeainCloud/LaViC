#ifndef PATHPLANNER_H
#define PATHPLANNER_H

#include "PathPlannerBase.h"
#include "Instagent.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT PathPlanner
{
public:
    static PathPlannerBase* get(const QString& plugin_name, QObject* parent);

};

}



#endif // PATHPLANNER_H
