#include "KlusterWebSocketServer.h"
#include <QAbstractSocket>
#include <iostream>
#include "src/OriginalThread.h"
#include "src/OriginalDateTime.h"
#include "loghelper.h"


#include "easy/profiler.h"
#if 1

KlusterWebSocketServer::KlusterWebSocketServer(const QString &servername, const char* host, int port, QObject *parent)
    : QObject(parent),
    m_isHaveConnectedNum(0),
    m_isListenConnected(false),
    m_wshub(nullptr),
    m_pHttpServerRunningThread(nullptr),
    m_servername(servername),
    m_host(host),
    m_port(port),
    m_recive_data_callback_func(nullptr)
{

    m_wshub = new websocketppserver();
//    m_wshub->set_access_channels(websocketpp::log::alevel::all);.
//    m_wshub->clear_access_channels(websocketpp::log::alevel::frame_payload);
    m_wshub->init_asio();
    m_wshub->set_access_channels(websocketpp::log::alevel::none); // 设置打印的日志等级
    m_wshub->set_open_handler(bind(&KlusterWebSocketServer::on_open_func_ptr, this, std::placeholders::_1)); // 绑定websocket连接到来时的回调函数
    m_wshub->set_close_handler(bind(&KlusterWebSocketServer::on_close_func_ptr, this, std::placeholders::_1)); // 绑定websocket连接断开时的回调函数

    m_wshub->set_message_handler(bind(&KlusterWebSocketServer::on_message_func_ptr, this, std::placeholders::_1, std::placeholders::_2));

    m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&KlusterWebSocketServer::thread_httpserver_callback_Loop, this, std::placeholders::_1), this);
}

KlusterWebSocketServer::~KlusterWebSocketServer()
{
    if (m_pHttpServerRunningThread)
    {
        delete m_pHttpServerRunningThread;
        m_pHttpServerRunningThread = nullptr;
    }

    if(m_wshub)
    {
        delete m_wshub;
    }

}

void KlusterWebSocketServer::listen()
{
    if (!m_isListenConnected)
    {
        m_wshub->set_reuse_addr(true);
#ifdef _MSC_VER
        m_wshub->listen(m_port);
#else
        websocketpp::lib::asio::ip::tcp::endpoint ep( websocketpp::lib::asio::ip::address::from_string(m_host), m_port);
        m_wshub->listen(ep);
#endif
        m_wshub->start_accept();

        m_isListenConnected = true;

        if (m_pHttpServerRunningThread)
        {
            m_pHttpServerRunningThread->start();
        }
        // 开始事件循环
        if(m_isListenConnected)
        {
            QString tracestr = QString("websocket server listen %1 %2 server on port %3").arg(m_servername).arg(QString::fromStdString(m_host)).arg(m_port);
            std::stringstream ss;
            ss<<tracestr.toStdString();
            TRACE_LOG_PRINT_EX2(ss);
        }
    }
}

void KlusterWebSocketServer::thread_httpserver_callback_Loop(void* param)
{
    run();
}


void KlusterWebSocketServer::on_open_func_ptr(websocketpp::connection_hdl hdl)
{
    websocketppserver::connection_ptr con = m_wshub->get_con_from_hdl(hdl);

    QString tracestr = QString("client connect %1 %2").arg(m_servername).arg(QString::number(reinterpret_cast<qint64>(con.get())));
    std::stringstream ss;
    ss<<tracestr.toStdString();
    TRACE_LOG_PRINT_EX2(ss);
    {
        QWriteLocker locker(&m_wsclientsMutex);
        m_wsclients.push_back(con);
    }
    m_isHaveConnectedNum++;
}

void KlusterWebSocketServer::on_close_func_ptr(websocketpp::connection_hdl hdl)
{
    websocketppserver::connection_ptr con = m_wshub->get_con_from_hdl(hdl);

    QString tracestr = QString("client disconnect %1 %2").arg(m_servername).arg(QString::number(reinterpret_cast<qint64>(con.get())));
    std::stringstream ss;
    ss<<tracestr.toStdString();
    TRACE_LOG_PRINT_EX2(ss);
    {
        QWriteLocker locker(&m_wsclientsMutex);
        if(m_wsclients.contains(con))
        {
            m_wsclients.removeAll(con);
        }
    }

    m_isHaveConnectedNum--;
}

void KlusterWebSocketServer::on_message_func_ptr(websocketpp::connection_hdl hdl, websocketppserver::message_ptr msg)
{
    std::string msg_str = msg->get_payload();
    if(m_recive_data_callback_func)
    {
        m_recive_data_callback_func((const BYTE*)msg_str.c_str(),msg_str.size());
    }
}

void KlusterWebSocketServer::set_recive_data_callback_func(RECIVE_DATA_CALLBACK_FUNC newRecive_data_callback_func)
{
    m_recive_data_callback_func = std::move(newRecive_data_callback_func);
}

int KlusterWebSocketServer::port() const
{
    return m_port;
}

void KlusterWebSocketServer::run()
{
    // 开始事件循环
    m_wshub->run();
    stdutils::OriDateTime::sleep(1);
}

void KlusterWebSocketServer::SendTextMessage(const QString &message)
{
    if(m_isListenConnected)
    {
        std::string transferstr = message.toStdString();
        {
            QReadLocker locker(&m_wsclientsMutex);
            for(websocketppserver::connection_ptr client : m_wsclients)
            {
                client->send(transferstr,websocketpp::frame::opcode::text);
            }
        }
    }
}

void KlusterWebSocketServer::SendBinaryMessage(const char *message, int isize)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    if(m_isListenConnected)
    {
        // 遍历所有WebSocket连接并发送消息
        {
            QReadLocker locker(&m_wsclientsMutex);
            for(websocketppserver::connection_ptr client : m_wsclients)
            {
                client->send(message,isize,websocketpp::frame::opcode::binary);
            }
        }
    }
}

int KlusterWebSocketServer::isConnectedNum()
{
    return m_isHaveConnectedNum;
}
#else

#include "uWS/uWS.h"
KlusterWebSocketServer::KlusterWebSocketServer(const QString &servername, const char* host, int port, QObject *parent)
    : QObject(parent),
    m_isHaveConnectedNum(0),
    m_isListenConnected(false),
	m_wshub(nullptr),
    m_pHttpServerRunningThread(nullptr),
    m_servername(servername),
    m_host(host),
    m_port(port),
    m_recive_data_callback_func(nullptr)
{

//    websocketpp::server echo_server;

//    echo_server.set_message_handler(&on_message);

//    echo_server.init_asio();
//    echo_server.listen(9002);
//    echo_server.start_accept();

//    echo_server.run();

	m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&KlusterWebSocketServer::thread_httpserver_callback_Loop, this, std::placeholders::_1), this);
		// 创建 uWS 的 EventLoop 实例
	 m_wshub = new uWS::Hub();

	// 连接 WebSocket 服务器
	// 监听连接是否成功
	m_wshub->onConnection([&](uWS::WebSocket<uWS::SERVER> *ws, uWS::HttpRequest req) {
		if (ws) {
            std::cout << "client connect "<<m_servername.toStdString()<<" server" << std::endl;
			emit connected();
		}
	});

	// 监听接收到的消息
	m_wshub->onMessage([&](uWS::WebSocket<uWS::SERVER> *ws, char *message, size_t length, uWS::OpCode opCode) {
		if (opCode == uWS::BINARY)
		{
			QByteArray by(message, length);
			onBinaryMessageReceived(by);
		}
	});

	m_wshub->onDisconnection([&](uWS::WebSocket<uWS::SERVER> *ws, int code, char *message, size_t length) {
        std::cout << "client disconnect "<<m_servername.toStdString()<<" server" << std::endl;
		emit closed();
	});

	connect(this, &KlusterWebSocketServer::closed, this, &KlusterWebSocketServer::onDisconnected);
	connect(this, &KlusterWebSocketServer::connected, this, &KlusterWebSocketServer::onConnected);
	if (m_pHttpServerRunningThread)
	{
		m_pHttpServerRunningThread->start();
	}
}

KlusterWebSocketServer::~KlusterWebSocketServer()
{
	if (m_pHttpServerRunningThread)
	{
		delete m_pHttpServerRunningThread;
		m_pHttpServerRunningThread = nullptr;
	}
	if (m_wshub)
	{
		delete m_wshub;
	}
}

void KlusterWebSocketServer::set_recive_data_callback_func(RECIVE_DATA_CALLBACK_FUNC newRecive_data_callback_func)
{
    m_recive_data_callback_func = std::move(newRecive_data_callback_func);
}

void KlusterWebSocketServer::listen()
{
    if (!m_isListenConnected)
    {

#ifdef _MSC_VER
        m_isListenConnected = m_wshub->listen(m_host.c_str(),m_port);
 //       m_isListenConnected = m_wshub->listen(m_port);
#else
        m_isListenConnected = m_wshub->listen(m_host.c_str(),m_port);
#endif
        if(m_isListenConnected)
        {
            QString tracestr = QString("listen %1 server on port %2").arg(m_servername).arg(m_port);
            LOG_PRINT_STR_EX(tracestr);
        }
    }
}

void KlusterWebSocketServer::thread_httpserver_callback_Loop(void* param)
{
	// 开始事件循环
	m_wshub->run();
}

void KlusterWebSocketServer::onConnected()
{
    m_isHaveConnectedNum++;
}

void KlusterWebSocketServer::onDisconnected()
{
    m_isHaveConnectedNum--;
}

void KlusterWebSocketServer::onTextMessageReceived(const QString &message)
{

}

void KlusterWebSocketServer::onBinaryMessageReceived(const QByteArray &message)
{
    if(m_recive_data_callback_func)
    {
        m_recive_data_callback_func((const BYTE*)message.data(),message.size());
    }
}

int KlusterWebSocketServer::port() const
{
    return m_port;
}

void KlusterWebSocketServer::setDataCallback(receive_callback func)
{
	m_func = std::move(func);
}

void KlusterWebSocketServer::SendTextMessage(const QString &message)
{
    if(m_isListenConnected)
    {
        std::string transferstr = message.toStdString();
        // 遍历所有WebSocket连接并发送消息
        m_wshub->getDefaultGroup<uWS::SERVER>().broadcast(transferstr.c_str(), transferstr.size(), uWS::TEXT);
    //    std::cout << " heartbeat server send data"<< transferstr.c_str() << std::endl;
    }
}

void KlusterWebSocketServer::SendBinaryMessage(const char *message, int isize)
{
    EASY_FUNCTION(profiler::colors::Yellow)
    if(m_isListenConnected)
    {
        // 遍历所有WebSocket连接并发送消息
        try
        {
            m_wshub->getDefaultGroup<uWS::SERVER>().broadcast(message, isize, uWS::BINARY);
            //    std::cout << " heartbeat server send data"<< transferstr.c_str() << std::endl;
        }
        catch(...)
        {
            LOG_PRINT_STR_EX("server send data failed");
        }
    }
}

int KlusterWebSocketServer::isConnectedNum()
{
    return m_isHaveConnectedNum;
}

#endif
