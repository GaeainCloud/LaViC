#include "SystemMonitor.h"

#include "src/OriginalDateTime.h"
#include "./proto/protoc/DebugInfo.pb.h"
SystemMonitor::SystemMonitor()
    :m_pbase(nullptr)
{

}

SystemMonitor::~SystemMonitor()
{
    if(m_pbase)
    {
        delete m_pbase;
    }

}


void SystemMonitor::init(const QString& groupname)
{

    if(groupname == QString("udpserver"))
    {
        auto ptr = new gaeactorcomm::GaeactorCommUdp();
        m_pbase = ptr;
        ptr->init(gaeactorcomm::GaeactorCommUdp::E_TYPE_SERVER, "127.0.0.1", 55555);
        ptr->set_callback(std::bind(&SystemMonitor::message_receive_callback,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3),
                          std::bind(&SystemMonitor::close,this));
        ptr->start();
    }
    else if (groupname == QString("tcpserver"))
    {
        gaeactorcomm::GaeactorCommTcpServer* pGaeactorCommTcpServer = new gaeactorcomm::GaeactorCommTcpServer();
        m_pbase = pGaeactorCommTcpServer;
        pGaeactorCommTcpServer->set_callback(std::bind(&SystemMonitor::on_receive_msg,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3),
                                             std::bind(&SystemMonitor::on_new_connect,this,std::placeholders::_1),
                                             std::bind(&SystemMonitor::on_close_connect,this,std::placeholders::_1));
        pGaeactorCommTcpServer->bind_and_listen("127.0.0.1", 12345);
        pGaeactorCommTcpServer->start();
    }
    else if (groupname == QString("tcpclient"))
    {
        gaeactorcomm::GaeactorCommTcpClient* pGaeactorCommTcpClient = new gaeactorcomm::GaeactorCommTcpClient();
        m_pbase = pGaeactorCommTcpClient;
        pGaeactorCommTcpClient->set_callback(std::bind(&SystemMonitor::on_receive_msg,this,std::placeholders::_1,std::placeholders::_2,std::placeholders::_3),
                                             std::bind(&SystemMonitor::on_connect,this,std::placeholders::_1));
        pGaeactorCommTcpClient->connect("127.0.0.1", 12345);
        pGaeactorCommTcpClient->start();
    }

}

void SystemMonitor::close()
{

}

void SystemMonitor::message_receive_callback(gaeactorcomm::SocketAddr& addr, const char* msg, UINT32 len)
{

    total_len += len;
    msg::DebugInfo::msg_Debug_Info_Array _msg_Debug_Info_Array;
    _msg_Debug_Info_Array.ParseFromArray(msg, len);
    static UINT64 datasize = 0;
    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static UINT64 lasttimestampmapms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 intervalms = fabs(currentTimeStamp - lasttimestampmapms);
    datasize+=len;
    static double KB_s = 0.0;
    static double MB_s = 0.0;
    static double GB_s = 0.0;
    if(intervalms > 1000)
    {
        lasttimestampmapms = currentTimeStamp;
        KB_s = datasize/1024;
        MB_s = KB_s/1024;
        GB_s = MB_s/1024;
        datasize = 0;
    }
    static uint64_t recvpackindex = 0;
    std::cout <<_msg_Debug_Info_Array.packindex()<<" "<<recvpackindex<<" "<<(_msg_Debug_Info_Array.packindex() - recvpackindex)<< " received total len: " <<total_len<<" cur len "<< len <<"  "<<KB_s<<" KB/S "<<MB_s<< " MB/S "<<GB_s<< " GB/S\n";
    recvpackindex++;
}

void SystemMonitor::on_new_connect(std::weak_ptr<gaeactorcomm::TcpConnection> status)
{
    std::cout <<" on_new_connect :  \n";
}
void SystemMonitor::on_close_connect(std::weak_ptr<gaeactorcomm::TcpConnection> status)
{

    std::cout <<" on_close_connect : \n";
}

void SystemMonitor::on_connect(gaeactorcomm::GaeactorCommTcpClient::E_CONNECT_STATUS_TYPE status)
{
    std::cout <<" on_connect : " <<status<<" \n";
}

void SystemMonitor::on_receive_msg(gaeactorcomm::TcpConnectionPtr,const char* msg,ssize_t len)
{
    total_len += len;

    static UINT64 datasize = 0;
    UINT64 currentTimeStamp = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    static UINT64 lasttimestampmapms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
    UINT64 intervalms = fabs(currentTimeStamp - lasttimestampmapms);
    datasize+=len;
    static double KB_s = 0.0;
    static double MB_s = 0.0;
    static double GB_s = 0.0;
    if(intervalms > 1000)
    {
        lasttimestampmapms = currentTimeStamp;
        KB_s = datasize/1024;
        MB_s = KB_s/1024;
        GB_s = MB_s/1024;
        datasize = 0;
    }
    std::cout << " received total len: " <<total_len<<" cur len "<< len <<"  "<<KB_s<<" KB/S "<<MB_s<< " MB/S "<<GB_s<< " GB/S\n";

}

