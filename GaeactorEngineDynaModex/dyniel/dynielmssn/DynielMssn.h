#ifndef DYNIELMSSN_H
#define DYNIELMSSN_H

#include "dynielmssn_global.h"
#include <iostream>
#include <QObject>
#include <QTimer>
#include <QJsonObject>
//#include <cpptime.h>
#include <QHash>

#include "TcpServer.h"
#include "Channel.h"

namespace dyncfgs {

class DynielConfigs;

}

namespace dynmssn {
class DYNIELMSSN_EXPORT DynielMssn : public QObject
{
    Q_OBJECT
public:
    explicit DynielMssn(QObject *parent = nullptr);
    virtual ~DynielMssn();

    void init(dyncfgs::DynielConfigs* cfgs);

private:

    static quint64 ptr2quint64(void* ptr);
    static quint64 socket_channel_ptr_2_quint64(const hv::SocketChannelPtr& schptr);

signals:

    void sig_start_timer();
    void sig_stop_timer();

private slots:

    void slot_time_out();
    void slot_start_timer();
    void slot_stop_timer();

private:

    void forwarding_playables(const hv::SocketChannelPtr& ichnl);
    void forwarding_callables(const hv::SocketChannelPtr& ichnl);

private:

    QTimer* timer_ = nullptr;
    quint64 cycle_count_ = 0;
    bool connected_ = false;

//    /**
//     * @brief srv_
//     * the high performant tcp server pointer
//     */
    hv::TcpServer* srv = nullptr;

    /**
     * @brief channels_
     * channel pointer address integer -> socket channel pointer
     */
    QHash<quint64, hv::SocketChannelPtr> channels_;


};

}

#endif // DYNIELMSSN_H
