#ifndef CognitiveKnowledgeGraphINTERFACE_H
#define CognitiveKnowledgeGraphINTERFACE_H

#include "CognitiveKnowledgeGraphBase.h"
#include "cognitivecluster_export_globals.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveKnowledgeGraphInterface {

public:
    
    virtual cgntv::CognitiveKnowledgeGraphBase* create_plugin(QObject* parent) = 0;
    virtual ~CognitiveKnowledgeGraphInterface() {}

};

}

Q_DECLARE_INTERFACE(cgntv::CognitiveKnowledgeGraphInterface, "cgntv.cognitiveknowledgegraph.interface")

#endif // CognitiveKnowledgeGraphINTERFACE_H
