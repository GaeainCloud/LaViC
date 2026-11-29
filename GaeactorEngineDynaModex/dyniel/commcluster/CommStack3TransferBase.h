#ifndef CommStack3TransferBASE_H
#define CommStack3TransferBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "CommStackPluginBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack3TransferBase : public CommStackPluginBase
{
    Q_OBJECT
public:
    explicit CommStack3TransferBase(QObject *parent = nullptr);

    virtual CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                    CommStackMetrics* metrics) = 0;

    virtual CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                    CommStackMetrics* metrics) = 0;

protected:


private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;


};




}



#endif // CommStack3TransferBASE_H
