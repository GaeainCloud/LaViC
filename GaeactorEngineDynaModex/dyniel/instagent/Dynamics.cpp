#include "Dynamics.h"
#include "InstagentCommon.h"
#include "DynamicsInterface.h"

iagnt::DynamicsBase *iagnt::Dynamics::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
#ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
#endif //  BUILD_DEBUG_SUFFIZ_D
    return iagnt::InstagentCommon::get<iagnt::DynamicsInterface,
        iagnt::DynamicsBase>(plugin_name_ex, parent);

}
