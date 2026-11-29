#include "PathPlanner.h"
#include "InstagentCommon.h"
#include "PathPlannerInterface.h"

iagnt::PathPlannerBase *iagnt::PathPlanner::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D
    return iagnt::InstagentCommon::get<iagnt::PathPlannerInterface,
                                       iagnt::PathPlannerBase>(plugin_name_ex, parent);

}
