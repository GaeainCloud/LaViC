#include "RCS.h"
#include "RCSCommon.h"
#include "RCSInterface.h"

namespace rcsmdl {

RCSBase *RCS::get(const QString &plugin_name, QObject *parent)
{    
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return rcsmdl::RCSCommon::get<rcsmdl::RCSInterface,
                                       rcsmdl::RCSBase>(plugin_name_ex, parent);
}

}


