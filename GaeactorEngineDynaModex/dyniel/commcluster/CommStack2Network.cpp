#include "CommStack2Network.h"
#include "CommClusterCommon.h"
#include "CommStack2NetworkInterface.h"

namespace cmmstk {

CommStack2NetworkBase *CommStack2Network::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return cmmstk::CommClusterCommon::get<cmmstk::CommStack2NetworkInterface,
                                         cmmstk::CommStack2NetworkBase>(plugin_name_ex, parent);
}

}


