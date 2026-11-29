#ifndef CommStack4ApplicationBASE_H
#define CommStack4ApplicationBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "CommStackPluginBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack4ApplicationBase : public CommStackPluginBase
{
    Q_OBJECT
public:
    explicit CommStack4ApplicationBase(QObject *parent = nullptr);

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



#endif // CommStack4ApplicationBASE_H
