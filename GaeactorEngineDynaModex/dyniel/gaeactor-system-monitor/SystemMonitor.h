#ifndef SYSTEM_MONITOR_H
#define SYSTEM_MONITOR_H

#include "gaeactor_comm_udp.h"
#include "gaeactor_comm_tcp_server.hpp"
#include "gaeactor_comm_tcp_client.h"
#include <QString>

class SystemMonitor
{
public:
    SystemMonitor();
    ~SystemMonitor();

    void init(const QString& groupname);
private:

    void close();
    void message_receive_callback(gaeactorcomm::SocketAddr& addr, const char* msg, UINT32 len);

    void on_new_connect(std::weak_ptr<gaeactorcomm::TcpConnection> status);
    void on_close_connect(std::weak_ptr<gaeactorcomm::TcpConnection> status);
    void on_connect(gaeactorcomm::GaeactorCommTcpClient::E_CONNECT_STATUS_TYPE status);
    void on_receive_msg(gaeactorcomm::TcpConnectionPtr,const char* msg,ssize_t len);
private:

    gaeactorcomm::GaeactorCommCommBase *m_pbase;

    int64_t total_len = 0;
    int32_t pack_index = 0;
};

#endif

