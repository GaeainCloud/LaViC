#include "CheckSum.h"
#include "AosKernelCommon.h"
#include "CheckSumInterface.h"
#include "CheckSumBase.h"

aos::CheckSumBase *aos::CheckSum::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return aos::AosKernelCommon::get<aos::CheckSumInterface, aos::CheckSumBase>(plugin_name_ex, parent);
}
