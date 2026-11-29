#ifndef KlusterWebSocketServer_H
#define KlusterWebSocketServer_H

#include <QObject>
#include <QMutex>
#include "base_define.h"
#include "gaeactor_utils_global.h"
typedef std::function<void (const BYTE*pdata, const UINT32& ilen)> RECIVE_DATA_CALLBACK_FUNC;
#if 1

#include <QReadWriteLock>
#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

typedef websocketpp::server<websocketpp::config::asio> websocketppserver;

namespace stdutils
{
    class OriThread;
};


class GAEACTOR_UTILS_EXPORT KlusterWebSocketServer : public QObject
{
    Q_OBJECT
public:
    explicit KlusterWebSocketServer(const QString& servername, const char* host,int port, QObject *parent = nullptr);
    ~KlusterWebSocketServer();
    void SendTextMessage(const QString& message);
    void SendBinaryMessage(const char * message,int isize);
    void listen();
    int isConnectedNum();

    int port() const;

    void run();

private:
    void thread_httpserver_callback_Loop(void* param);

public :
    void on_open_func_ptr(websocketpp::connection_hdl hdl);
    void on_close_func_ptr(websocketpp::connection_hdl hdl);
    void on_message_func_ptr(websocketpp::connection_hdl hdl, websocketppserver::message_ptr msg);
    void set_recive_data_callback_func(RECIVE_DATA_CALLBACK_FUNC newRecive_data_callback_func);

private:
    int m_isHaveConnectedNum;
    bool m_isListenConnected;
    websocketppserver *m_wshub;
    QReadWriteLock m_wsclientsMutex;
    QList<websocketppserver::connection_ptr> m_wsclients;
    stdutils::OriThread *m_pHttpServerRunningThread;
    const QString m_servername;
    std::string m_host;
    int m_port;

    RECIVE_DATA_CALLBACK_FUNC m_recive_data_callback_func;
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

class GAEACTOR_UTILS_EXPORT KlusterWebSocketServer : public QObject
{
    Q_OBJECT
public:
    explicit KlusterWebSocketServer(const QString& servername, const char* host,int port, QObject *parent = nullptr);
    ~KlusterWebSocketServer();
    void SendTextMessage(const QString& message);
    void SendBinaryMessage(const char * message,int isize);
    void listen();
    int isConnectedNum();

    void setDataCallback(receive_callback func);
    int port() const;

    void set_recive_data_callback_func(RECIVE_DATA_CALLBACK_FUNC newRecive_data_callback_func);
signals:
    void closed();
    void connected();

private:
	void thread_httpserver_callback_Loop(void* param);
private slots:
    void onConnected();
    void onDisconnected();
    void onTextMessageReceived(const QString& message);    
    void onBinaryMessageReceived(const QByteArray &message);
private:
    int m_isHaveConnectedNum;
    bool m_isListenConnected;
	uWS::Hub *m_wshub;
	stdutils::OriThread *m_pHttpServerRunningThread;
    receive_callback m_func;
    const QString m_servername;
	std::string m_host;
	int m_port;

    RECIVE_DATA_CALLBACK_FUNC m_recive_data_callback_func;
};

#endif
#endif // KlusterWebSocketClient_H
