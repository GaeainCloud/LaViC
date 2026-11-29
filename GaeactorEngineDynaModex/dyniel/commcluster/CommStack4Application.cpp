#include "CommStack4Application.h"
#include "CommClusterCommon.h"
#include "CommStack4ApplicationInterface.h"

namespace cmmstk {

CommStack4ApplicationBase *CommStack4Application::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return cmmstk::CommClusterCommon::get<cmmstk::CommStack4ApplicationInterface,
                                          cmmstk::CommStack4ApplicationBase>(plugin_name_ex, parent);
}

}


