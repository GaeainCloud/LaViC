#include "KlusterWebSocketClient.h"

#if _DEBUG
#include "src/OriginalThread.h"
#include "src/OriginalDateTime.h"

KlusterWebSocketClient::KlusterWebSocketClient(const QUrl& url, QObject *parent)
	: QObject(parent),
	m_url(url),
	m_isConnected(false),
	m_wshub(nullptr),
	m_reconnectTimer(nullptr),
    m_binary_func(nullptr),
    m_text_func(nullptr),
	m_pHttpServerRunningThread(nullptr)
{
#ifdef _MSC_VER
    m_hDataDealThread = new stdutils::OriThread(std::bind(&KlusterWebSocketClient::data_deal_thread_func,this,std::placeholders::_1),\
                                                nullptr,\
                                                THREAD_PRIORITY_NORMAL);
#else
    m_hDataDealThread = new stdutils::OriThread(std::bind(&DriverPoolProcessor::data_deal_thread_func,this,std::placeholders::_1),\
                                                nullptr,\
                                                2);
#endif
    m_hDataDealThread->start();

	m_urlstdstr = m_url.toString().toStdString();

	// 创建 uWS 的 EventLoop 实例
	m_wshub = new websocketppclient();
	//    m_wshub->set_access_channels(websocketpp::log::alevel::all);.
	//    m_wshub->clear_access_channels(websocketpp::log::alevel::frame_payload);
	m_wshub->init_asio();

	m_wshub->set_access_channels(websocketpp::log::alevel::none); // 设置打印的日志等级
	m_wshub->set_open_handler(bind(&KlusterWebSocketClient::on_open_func_ptr, this, std::placeholders::_1)); // 绑定websocket连接到来时的回调函数
	m_wshub->set_close_handler(bind(&KlusterWebSocketClient::on_close_func_ptr, this, std::placeholders::_1)); // 绑定websocket连接断开时的回调函数

	m_wshub->set_message_handler(bind(&KlusterWebSocketClient::on_message_func_ptr, this, std::placeholders::_1, std::placeholders::_2));

	m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&KlusterWebSocketClient::thread_httpserver_callback_Loop, this, std::placeholders::_1), this);


	m_reconnectTimer = new QTimer(this);
    connect(m_reconnectTimer, &QTimer::timeout, [&](){
        m_dealfullCond.wakeAll();
    });

	connect(this, &KlusterWebSocketClient::closed, this, &KlusterWebSocketClient::onDisconnected);
	connect(this, &KlusterWebSocketClient::connected, this, &KlusterWebSocketClient::onConnected);
	if (m_pHttpServerRunningThread)
	{
		m_pHttpServerRunningThread->start();
	}
	onDisconnected();
}

KlusterWebSocketClient::~KlusterWebSocketClient()
{
	if (m_reconnectTimer)
	{
		m_reconnectTimer->deleteLater();
	}

	if (m_pHttpServerRunningThread)
	{
		delete m_pHttpServerRunningThread;
		m_pHttpServerRunningThread = nullptr;
	}
	if (m_wshub)
	{
		delete m_wshub;
	}

    if (m_hDataDealThread != nullptr)
    {
        delete m_hDataDealThread;
        m_hDataDealThread = nullptr;
    }
}

void KlusterWebSocketClient::Connect()
{
	if (!m_isConnected && m_wshub)
	{
		websocketpp::lib::error_code ec;
		m_pcon = m_wshub->get_connection(m_urlstdstr, ec);
		if (ec) {
			std::cout << "could not create connection because: " << ec.message() << std::endl;
			return ;
		}

		m_wshub->connect(m_pcon);
	}
}

void KlusterWebSocketClient::on_open_func_ptr(websocketpp::connection_hdl hdl)
{
	std::cout << "connect server" << std::endl;
	emit connected();
}

void KlusterWebSocketClient::on_close_func_ptr(websocketpp::connection_hdl hdl)
{
	std::cout << "disconnect server" << std::endl;
	emit closed();
}

void KlusterWebSocketClient::on_message_func_ptr(websocketpp::connection_hdl hdl, websocketppclient::message_ptr msg)
{
	QByteArray by(msg->get_payload().c_str(), msg->get_payload().size());
	onBinaryMessageReceived(by);
}

void KlusterWebSocketClient::thread_httpserver_callback_Loop(void* param)
{
	// 开始事件循环
	m_wshub->run();
	stdutils::OriDateTime::sleep(1);
}

void KlusterWebSocketClient::data_deal_thread_func(void *pParam)
{
    m_dealfullCond.wait(&m_dealmutex);
    Connect();
}

void KlusterWebSocketClient::onConnected()
{
	m_isConnected = true;
	m_reconnectTimer->stop();
}

void KlusterWebSocketClient::onDisconnected()
{
	m_isConnected = false;
	m_reconnectTimer->start(5000);
}

void KlusterWebSocketClient::onTextMessageReceived(const QString &message)
{
    if(m_text_func)
    {
        m_text_func(message);
    }
}

void KlusterWebSocketClient::onBinaryMessageReceived(const QByteArray &message)
{
    const BYTE*pOriginaldata = (const BYTE*)message.data();
    const UINT32& iOriginallen = message.size();
    if(m_binary_func)
    {
        m_binary_func(pOriginaldata, iOriginallen);
    }
}

QUrl KlusterWebSocketClient::url() const
{
	return m_url;
}

void KlusterWebSocketClient::setTextDataCallback(TEXT_RECIVE_DATA_CALLBACK_FUNC func)
{
    m_text_func = std::move(func);
}

void KlusterWebSocketClient::setBinaryDataCallback(BINARY_RECIVE_DATA_CALLBACK_FUNC func)
{
    m_binary_func = std::move(func);
}

void KlusterWebSocketClient::SendTextMessage(const QString &message)
{
}

void KlusterWebSocketClient::SendBinaryMessage(const char * message, int isize)
{
	m_wshub->send(m_pcon,message, isize, websocketpp::frame::opcode::binary);
}

bool KlusterWebSocketClient::isConnected()
{
	return m_isConnected;
}

void KlusterWebSocketClient::terminateConnect()
{
    m_reconnectTimer->stop();


    websocketpp::close::status::value code = websocketpp::close::status::force_tcp_drop;
    std::string reason;
    if (m_pcon)
    {
        m_pcon->close(code,reason);
    }
}
void KlusterWebSocketClient::reConnect()
{
    m_isConnected = false;
    m_reconnectTimer->start(5000);
}

#else
#include <iostream>
#include "src/OriginalThread.h"
KlusterWebSocketClient::KlusterWebSocketClient(const QUrl& url, QObject *parent)
	: QObject(parent),
	m_url(url),
	m_isConnected(false),
	m_wshub(nullptr),
	m_reconnectTimer(nullptr),
    m_pHttpServerRunningThread(nullptr),
    m_binary_func(nullptr),
    m_text_func(nullptr),
    m_hDataDealThread(nullptr)
{
#ifdef _MSC_VER
    m_hDataDealThread = new stdutils::OriThread(std::bind(&KlusterWebSocketClient::data_deal_thread_func,this,std::placeholders::_1),\
                                                nullptr,\
                                                THREAD_PRIORITY_NORMAL);
#else
    m_hDataDealThread = new stdutils::OriThread(std::bind(&KlusterWebSocketClient::data_deal_thread_func,this,std::placeholders::_1),\
                                                nullptr,\
                                                2);
#endif
    m_hDataDealThread->start();

    wshandle = nullptr;
	m_urlstdstr = m_url.toString().toStdString();

	m_pHttpServerRunningThread = new stdutils::OriThread(std::bind(&KlusterWebSocketClient::thread_httpserver_callback_Loop, this, std::placeholders::_1), this);
	// 创建 uWS 的 EventLoop 实例
	m_wshub = new uWS::Hub();

	// 连接 WebSocket 服务器
	// 监听连接是否成功
    m_wshub->onConnection([&](uWS::WebSocket<uWS::CLIENT> *ws, uWS::HttpRequest req) {
		if (ws) {
            wshandle = ws;
			std::cout << "connect server" << std::endl;
			emit connected();
		}
	});

	// 监听接收到的消息
	m_wshub->onMessage([&](uWS::WebSocket<uWS::CLIENT> *ws, char *message, size_t length, uWS::OpCode opCode) {
		if (opCode == uWS::BINARY)
		{
			QByteArray by(message, length);
			onBinaryMessageReceived(by);
		}
	});

	m_wshub->onDisconnection([&](uWS::WebSocket<uWS::CLIENT> *ws, int code, char *message, size_t length) {
		std::cout << "disconnect server" << std::endl;
        wshandle = nullptr;
		emit closed();
	});

    m_reconnectTimer = new QTimer(this);
    connect(m_reconnectTimer, &QTimer::timeout, [&](){
        m_dealfullCond.wakeAll();
    });

	connect(this, &KlusterWebSocketClient::closed, this, &KlusterWebSocketClient::onDisconnected);
	connect(this, &KlusterWebSocketClient::connected, this, &KlusterWebSocketClient::onConnected);
	if (m_pHttpServerRunningThread)
	{
		m_pHttpServerRunningThread->start();
	}
	onDisconnected();
}

KlusterWebSocketClient::~KlusterWebSocketClient()
{
	if (m_reconnectTimer)
	{
		m_reconnectTimer->deleteLater();
	}

	if (m_pHttpServerRunningThread)
	{
		delete m_pHttpServerRunningThread;
		m_pHttpServerRunningThread = nullptr;
	}
	if (m_wshub)
	{
		delete m_wshub;
	}

    if (m_hDataDealThread != nullptr)
    {
        delete m_hDataDealThread;
        m_hDataDealThread = nullptr;
    }
}

void KlusterWebSocketClient::data_deal_thread_func(void *pParam)
{
    m_dealfullCond.wait(&m_dealmutex);
    Connect();
}

void KlusterWebSocketClient::Connect()
{
	if (!m_isConnected)
	{
		m_wshub->connect(m_urlstdstr.c_str());
	}
}

void KlusterWebSocketClient::thread_httpserver_callback_Loop(void* param)
{
	// 开始事件循环
	m_wshub->run();
}

void KlusterWebSocketClient::onConnected()
{
	m_isConnected = true;
	m_reconnectTimer->stop();
}

void KlusterWebSocketClient::onDisconnected()
{
	m_isConnected = false;
	m_reconnectTimer->start(5000);
}

void KlusterWebSocketClient::onTextMessageReceived(const QString &message)
{
    if(m_text_func)
    {
        m_text_func(message);
    }
}

void KlusterWebSocketClient::onBinaryMessageReceived(const QByteArray &message)
{
    const BYTE*pOriginaldata = (const BYTE*)message.data();
    const UINT32& iOriginallen = message.size();
    if(m_binary_func)
    {
        m_binary_func(pOriginaldata, iOriginallen);
    }
}

QUrl KlusterWebSocketClient::url() const
{
    return m_url;
}

void KlusterWebSocketClient::setTextDataCallback(TEXT_RECIVE_DATA_CALLBACK_FUNC func)
{
    m_text_func = std::move(func);
}

void KlusterWebSocketClient::setBinaryDataCallback(BINARY_RECIVE_DATA_CALLBACK_FUNC func)
{
    m_binary_func = std::move(func);
}

void KlusterWebSocketClient::SendTextMessage(const QString &message)
{
}

void KlusterWebSocketClient::SendBinaryMessage(const char *message, int isize)
{
    if(wshandle)
    {
        wshandle->send(message, isize, uWS::OpCode::BINARY);
    }
}

bool KlusterWebSocketClient::isConnected()
{
	return m_isConnected;
}


void KlusterWebSocketClient::terminateConnect()
{
	m_reconnectTimer->stop();
	if (wshandle)
	{
		wshandle->terminate();
    }
    std::cout << "+++++++++++++++++++++++++gaeactor_hub.exe data trans terminateConnect+++++++++++++++++++++++++" << std::endl;
}

void KlusterWebSocketClient::reConnect()
{
	m_isConnected = false;
    m_reconnectTimer->start(5000);
    std::cout << "+++++++++++++++++++++++++gaeactor_hub.exe data trans reConnect+++++++++++++++++++++++++" << std::endl;
}

#endif
