#include "HeightEvent.h"
#include "HeightEventCommon.h"
#include "HeightEventInterface.h"

namespace hgtevt {

HeightEventBase *HeightEvent::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return hgtevt::HeightEventCommon::get<hgtevt::HeightEventInterface,
                                       hgtevt::HeightEventBase>(plugin_name_ex, parent);
}

}


