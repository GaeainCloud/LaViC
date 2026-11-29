#ifndef KlusterWebSocketClient_H
#define KlusterWebSocketClient_H

#include <QObject>
#include <QUrl>
#include <QTimer>
#include "gaeactor_utils_global.h"
#include "base_define.h"


typedef std::function<void (const BYTE*pdata, const UINT32& ilen)> BINARY_RECIVE_DATA_CALLBACK_FUNC;

typedef std::function<void (const QString& pdata)> TEXT_RECIVE_DATA_CALLBACK_FUNC;
#if _DEBUG
#include <websocketpp/config/asio_no_tls_client.hpp>
#include <websocketpp/client.hpp>

typedef websocketpp::client<websocketpp::config::asio_client> websocketppclient;


namespace stdutils
{
class OriThread;
};
#include "./src/OriginalMutex.h"
class GAEACTOR_UTILS_EXPORT KlusterWebSocketClient : public QObject
{
	Q_OBJECT
public:
	explicit KlusterWebSocketClient(const QUrl& url, QObject *parent = nullptr);
	~KlusterWebSocketClient();
	void SendTextMessage(const QString& message);
	void SendBinaryMessage(const char * message, int isize);
	void Connect();
    bool isConnected();
    void terminateConnect();
    void reConnect();
    QUrl url() const;
    void setBinaryDataCallback(BINARY_RECIVE_DATA_CALLBACK_FUNC func);
    void setTextDataCallback(TEXT_RECIVE_DATA_CALLBACK_FUNC func);
signals:
	void closed();
	void textMessageReceived(const QString& message);
	void binaryMessageReceived(const QByteArray &message);
	void connected();
public:
	void on_open_func_ptr(websocketpp::connection_hdl hdl);
	void on_close_func_ptr(websocketpp::connection_hdl hdl);
	void on_message_func_ptr(websocketpp::connection_hdl hdl, websocketppclient::message_ptr msg);

private:
	void thread_httpserver_callback_Loop(void* param);

    void data_deal_thread_func(void *pParam);
private slots:
	void onConnected();
	void onDisconnected();
	void onTextMessageReceived(const QString& message);
	void onBinaryMessageReceived(const QByteArray &message);
private:
	QUrl m_url;
	std::string m_urlstdstr;
	bool m_isConnected;
	websocketppclient *m_wshub;
	QTimer *m_reconnectTimer;
    stdutils::OriThread *m_pHttpServerRunningThread;
    BINARY_RECIVE_DATA_CALLBACK_FUNC m_binary_func;
    TEXT_RECIVE_DATA_CALLBACK_FUNC m_text_func;
	websocketppclient::connection_ptr m_pcon;

    stdutils::OriThread* m_hDataDealThread;
    stdutils::OriMutexLock m_dealmutex;
    stdutils::OriWaitCondition m_dealfullCond;
};
#else
namespace uWS
{
	class Hub;
};

namespace stdutils
{
    class OriThread;
};
#include "./src/OriginalMutex.h"

#include "uWS/uWS.h"
class GAEACTOR_UTILS_EXPORT KlusterWebSocketClient : public QObject
{
    Q_OBJECT
public:
    explicit KlusterWebSocketClient(const QUrl& url, QObject *parent = nullptr);
    ~KlusterWebSocketClient();
    void SendTextMessage(const QString& message);    
    void SendBinaryMessage(const char * message, int isize);
    void Connect();
    bool isConnected();

    QUrl url() const;
    void setBinaryDataCallback(BINARY_RECIVE_DATA_CALLBACK_FUNC func);
    void setTextDataCallback(TEXT_RECIVE_DATA_CALLBACK_FUNC func);

    void terminateConnect();
	void reConnect();
signals:
    void closed();
    void textMessageReceived(const QString& message);
    void binaryMessageReceived(const QByteArray &message);
    void connected();

private:
	void thread_httpserver_callback_Loop(void* param);
    void data_deal_thread_func(void *pParam);
private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString& message);    
    void onBinaryMessageReceived(const QByteArray &message);
private:
    QUrl m_url;
	std::string m_urlstdstr;
    bool m_isConnected;
	uWS::Hub *m_wshub;

    uWS::WebSocket<uWS::CLIENT> *wshandle;
	QTimer *m_reconnectTimer;
	stdutils::OriThread *m_pHttpServerRunningThread;
    BINARY_RECIVE_DATA_CALLBACK_FUNC m_binary_func;
    TEXT_RECIVE_DATA_CALLBACK_FUNC m_text_func;


    stdutils::OriThread* m_hDataDealThread;
    stdutils::OriMutexLock m_dealmutex;
    stdutils::OriWaitCondition m_dealfullCond;
};
#endif

#endif // KlusterWebSocketClient_H
