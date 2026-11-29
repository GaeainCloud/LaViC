#ifndef COMMSTACK1DATALINKBASE_H
#define COMMSTACK1DATALINKBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "CommStackPluginBase.h"
#include "commcluster_export_globals.h"
#include "ferber_queue.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack1DataLinkBase : public CommStackPluginBase
{
    Q_OBJECT
public:
    explicit CommStack1DataLinkBase(QObject *parent = nullptr);

    virtual CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                    CommStackMetrics* metrics) = 0;

    virtual CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                    CommStackMetrics* metrics) = 0;





protected:


    CircularQueue* q = nullptr;


private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;



};




}



#endif // COMMSTACK1DATALINKBASE_H
