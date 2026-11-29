#include "CognitiveKnowledgeGraph.h"
#include "CognitiveClusterCommon.h"
#include "CognitiveKnowledgeGraphInterface.h"

namespace cgntv {

CognitiveKnowledgeGraphBase *CognitiveKnowledgeGraph::get(const QString &plugin_name, QObject *parent)
{
    QString plugin_name_ex = plugin_name;
    #ifdef  BUILD_DEBUG_SUFFIZ_D
    if (!plugin_name_ex.endsWith("d"))
    {
        plugin_name_ex += "d";
    }
    #endif //  BUILD_DEBUG_SUFFIZ_D
    return cgntv::CognitiveClusterCommon::get<cgntv::CognitiveKnowledgeGraphInterface,
                                          cgntv::CognitiveKnowledgeGraphBase>(plugin_name_ex, parent);
}

}


