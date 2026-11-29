#pragma once
#include <QObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QJsonObject>
#include <QUuid>

// 本地 IPC 服务：QLocalServer + 简单双向JSON-RPC
class EnvIpcServer : public QObject {
    Q_OBJECT
public:
    explicit EnvIpcServer(QObject* parent = nullptr);
    ~EnvIpcServer();

    // 启动 IPC，注册服务名
    bool start(const QString& serverName);

    // 回复请求
    void respond(QUuid requestId, const QJsonObject& payload);

signals:
    // 请求到达：方法名、参数与请求ID
    void signalRequest(const QString& method, const QJsonObject& params, QUuid requestId);
    // 连接/断开通知
    void signalClientConnected(const QString& name);
    void signalClientDisconnected(const QString& name);

private:
    QLocalServer m_server;
    QHash<QUuid, QLocalSocket*> m_pending;

private slots:
    void onNewConnection();
    void onSocketReadyRead();
    void onSocketDisconnected();
};

