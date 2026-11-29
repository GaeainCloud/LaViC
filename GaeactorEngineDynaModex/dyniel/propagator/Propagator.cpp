#include "Propagator.h"
#include "PropagatorCommon.h"
#include "PropagatorInterface.h"

namespace ppgt {

PropagatorBase *Propagator::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D
    return ppgt::PropagatorCommon::get<ppgt::PropagatorInterface,
                                       ppgt::PropagatorBase>(plugin_name_ex, parent);
}

}


