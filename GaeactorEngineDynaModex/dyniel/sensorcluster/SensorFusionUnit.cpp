#include "SensorFusionUnit.h"
#include "SensorClusterCommon.h"
#include "SensorFusionUnitInterface.h"

snscr::SensorFusionUnitBase *snscr::SensorFusionUnit::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return snscr::SensorClusterCommon::get<snscr::SensorFusionUnitInterface,
                                           snscr::SensorFusionUnitBase>(plugin_name_ex, parent);
}
