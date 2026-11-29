#include "CommStack3Transfer.h"
#include "CommClusterCommon.h"
#include "CommStack3TransferInterface.h"

namespace cmmstk {

CommStack3TransferBase *CommStack3Transfer::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D

    return cmmstk::CommClusterCommon::get<cmmstk::CommStack3TransferInterface,
                                         cmmstk::CommStack3TransferBase>(plugin_name_ex, parent);
}

}


