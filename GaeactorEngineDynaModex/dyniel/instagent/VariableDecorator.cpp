#include "VariableDecorator.h"
#include "InstagentCommon.h"
#include "VariableDecoratorInterface.h"

iagnt::VariableDecoratorBase* iagnt::VariableDecorator::get(const QString &plugin_name,
                                                           QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D
    return iagnt::InstagentCommon::get<iagnt::VariableDecoratorInterface,
                                       iagnt::VariableDecoratorBase>(plugin_name_ex,
                                                                     parent);
}
