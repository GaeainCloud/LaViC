#include "CognitiveEMSigFeature.h"
#include "CognitiveClusterCommon.h"
#include "CognitiveEMSigFeatureInterface.h"

namespace cgntv {

CognitiveEMSigFeatureBase *CognitiveEMSigFeature::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D
    return cgntv::CognitiveClusterCommon::get<cgntv::CognitiveEMSigFeatureInterface,
                                              cgntv::CognitiveEMSigFeatureBase>(plugin_name_ex, parent);
}

}


