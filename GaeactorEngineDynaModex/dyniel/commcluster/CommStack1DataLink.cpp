#include "CommStack1DataLink.h"
#include "CommClusterCommon.h"
#include "CommStack1DataLinkInterface.h"

namespace cmmstk {

CommStack1DataLinkBase *CommStack1DataLink::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return cmmstk::CommClusterCommon::get<cmmstk::CommStack1DataLinkInterface,
                                          cmmstk::CommStack1DataLinkBase>(plugin_name_ex, parent);
}

}


