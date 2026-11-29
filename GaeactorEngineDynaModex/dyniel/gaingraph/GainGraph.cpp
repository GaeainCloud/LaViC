#include "GainGraph.h"
#include "GainGraphCommon.h"
#include "GainGraphInterface.h"

namespace ggph {

GainGraphBase *GainGraph::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return ggph::GainGraphCommon::get<ggph::GainGraphInterface,
                                       ggph::GainGraphBase>(plugin_name_ex, parent);
}

}


