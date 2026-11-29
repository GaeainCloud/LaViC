#include "FreqDist.h"
#include "FreqDistCommon.h"
#include "FreqDistInterface.h"

namespace frqdst {

FreqDistBase *FreqDist::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return frqdst::FreqDistCommon::get<frqdst::FreqDistInterface,
                                       frqdst::FreqDistBase>(plugin_name_ex, parent);
}

}


