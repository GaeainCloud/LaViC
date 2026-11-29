#ifndef CognitiveKnowledgeGraphBASE_H
#define CognitiveKnowledgeGraphBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "CognitiveClusterCommon.h"
#include "CognitiveClusterGlobals.h"
#include "cognitivecluster_export_globals.h"
#include "CognitiveBase.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveKnowledgeGraphBase : public CognitiveBase
{
    Q_OBJECT
public:
    explicit CognitiveKnowledgeGraphBase(QObject *parent = nullptr);

protected:


private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;


};




}



#endif // CognitiveKnowledgeGraphBASE_H
