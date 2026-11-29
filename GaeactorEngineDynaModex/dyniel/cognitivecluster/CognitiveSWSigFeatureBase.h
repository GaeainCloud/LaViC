#ifndef CognitiveSWSigFeatureBASE_H
#define CognitiveSWSigFeatureBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "cognitivecluster_export_globals.h"
#include "CognitiveBase.h"
namespace cgntv {

class COGNITIVECLUSTER_EXPORT CognitiveSWSigFeatureBase : public CognitiveBase
{
    Q_OBJECT
public:
    explicit CognitiveSWSigFeatureBase(QObject *parent = nullptr);

protected:


private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;


};




}



#endif // CognitiveSWSigFeatureBASE_H
