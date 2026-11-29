#ifndef CognitiveEMSigFeatureBASE_H
#define CognitiveEMSigFeatureBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "cognitivecluster_export_globals.h"
#include "CognitiveBase.h"

namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveEMSigFeatureBase : public CognitiveBase
{
    Q_OBJECT
public:
    explicit CognitiveEMSigFeatureBase(QObject *parent = nullptr);

protected:


private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;


};




}



#endif // CognitiveEMSigFeatureBASE_H
