#include "DynielMssn.h"

#include "EventLoop.h"
#include "EventLoopThread.h"
#include "EventLoopThreadPool.h"

#include <QString>
#include <QByteArray>

#include "FrameEngineCore.h"

#include "DynielConfigs.h"

dynmssn::DynielMssn::DynielMssn(QObject *parent)
    : QObject(parent)
    , timer_(new QTimer(this))
    , srv(new hv::TcpServer())
{
    connect(this->timer_,
            &QTimer::timeout,
            this,
            &DynielMssn::slot_time_out);
    connect(this,
            &DynielMssn::sig_start_timer,
            this,
            &DynielMssn::slot_start_timer, Qt::QueuedConnection);
    connect(this,
            &DynielMssn::sig_stop_timer,
            this,
            &DynielMssn::slot_stop_timer, Qt::QueuedConnection);

    this->channels_.clear();
}

dynmssn::DynielMssn::~DynielMssn(){
    if (timer_) {
        timer_->deleteLater();
        timer_ = nullptr;
    }
}

void dynmssn::DynielMssn::init(dyncfgs::DynielConfigs* cfgs)
{
    const quint16 port = static_cast<quint16>(cfgs->server_settings.server_port_);
    auto listenfd = srv->createsocket(port);
    if (listenfd < 0) {
        std::cout << "Create server socket failed." << std::endl;
        return;
    }
    auto interv = cfgs->server_settings.tick_min_interval_;
    if (interv < 5) {
        interv = 5;
    }
    this->timer_->setInterval(interv);

    // "FRAME_dynielmate_mathphys_model_protocol__R9M2F";
    const QString engine_canonical_name = cfgs->general_settings.engine_;
    auto fec = aos::FrameEngineCore::load_engine(qApp, engine_canonical_name);
    if (fec != nullptr) {
        std::cout << QString("Engne: %1 loaded.").arg(fec->canonical_name()).toStdString() << std::endl;
    } else {
        std::cout << "Failed to load engine: " << engine_canonical_name.toStdString() << std::endl;
    }

    auto lstn = QString("server listen on port %1, listenfd=%2 ...\n").arg(port).arg(listenfd);
    std::cout << lstn.toStdString() << std::endl;

    srv->onConnection = [this, &interv](const hv::SocketChannelPtr& channel) {
        std::string peeraddr = channel->peeraddr();
        quint64 ischptr = dynmssn::DynielMssn::socket_channel_ptr_2_quint64(channel);
        if (channel->isConnected()) {
            auto out = QString("%1 connected! connfd=%2 id=%3 tid=%4\n")
                           .arg(peeraddr.c_str())
                           .arg(channel->fd())
                           .arg(channel->id())
                           .arg(hv::currentThreadEventLoop->tid());
            std::cout << out.toStdString() << std::endl;

            // start play functions
            this->connected_ = true;
            if (!this->channels_.contains(ischptr)) {
                this->channels_.insert(ischptr, channel);
                if (this->channels_.size() == 1) {
                    emit sig_start_timer();
                }
            }
        } else {
            auto out = QString("%1 disconnected! connfd=%2 id=%3 tid=%4\n")
                           .arg(peeraddr.c_str())
                           .arg(channel->fd())
                           .arg(channel->id())
                           .arg(hv::currentThreadEventLoop->tid());
            std::cout << out.toStdString() << std::endl;
            // start play functions
            this->connected_ = false;
            // supposed to free channel
            if (this->channels_.contains(ischptr)) {
                auto ch = this->channels_.value(ischptr);
                ch.reset();
                this->channels_.remove(ischptr);
            }
            if (this->channels_.isEmpty()) {
                emit sig_stop_timer();
            }
        }
    };
    srv->onMessage = [](const hv::SocketChannelPtr& channel,
                        hv::Buffer* buf) {
        // echo
        QByteArray ba(static_cast<char*>(buf->data()),
                      static_cast<int>(buf->size()));
        std::cout << ba.toHex().toStdString() << std::endl;
        channel->write(buf);
    };
    srv->setThreadNum(4);

    srv->start();
}

quint64 dynmssn::DynielMssn::ptr2quint64(void *ptr)
{
    return reinterpret_cast<quint64>(ptr);
}

quint64 dynmssn::DynielMssn::socket_channel_ptr_2_quint64(const hv::SocketChannelPtr &schptr)
{
    return dynmssn::DynielMssn::ptr2quint64(static_cast<void*>(schptr.get()));
}

void dynmssn::DynielMssn::slot_time_out()
{
//    if (this->started_ && this->channel_.get() != nullptr) {
    if (!this->channels_.isEmpty()) {
        //        std::cout << "Processing Channels..."  << std::endl;
        this->cycle_count_++;
        for (auto channel : this->channels_) {
            //            std::cout << "Channel Prt:" << socket_channel_ptr_2_quint64(channel) << std::endl;
            //
            //
            // forwarding datastream
            //
            //
            // 1. forwarding playables
            forwarding_playables(channel);
            // 2. forwarding callables
            forwarding_callables(channel);
        }
    }
}

void dynmssn::DynielMssn::slot_start_timer()
{
    this->timer_->start();
}

void dynmssn::DynielMssn::slot_stop_timer()
{
    this->timer_->stop();
}

void dynmssn::DynielMssn::forwarding_playables(const hv::SocketChannelPtr &channel)
{
    // check current mode
}

void dynmssn::DynielMssn::forwarding_callables(const hv::SocketChannelPtr &channel)
{
    // check current mode
}
