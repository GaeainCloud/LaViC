#ifndef CognitiveKnowledgeGraph_H
#define CognitiveKnowledgeGraph_H

#include "CognitiveKnowledgeGraphBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveKnowledgeGraph
{
public:
    static CognitiveKnowledgeGraphBase* get(const QString& plugin_name,
                                            QObject* parent = nullptr);


};

}




#endif // CognitiveKnowledgeGraph_H
