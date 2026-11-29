#include "EnvIpcServer.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QByteArray>
#include <QDebug>

// 简单报文格式：
// 请求：{"id":"<uuid>", "method":"getWeather", "params":{...}}\n
// 响应：{"id":"<uuid>", "result":{...}}\n

EnvIpcServer::EnvIpcServer(QObject* parent)
    : QObject(parent)
{
    connect(&m_server, &QLocalServer::newConnection,
            this, &EnvIpcServer::onNewConnection);
}

EnvIpcServer::~EnvIpcServer() = default;

bool EnvIpcServer::start(const QString& serverName)
{
    QLocalServer::removeServer(serverName);
    bool ok = m_server.listen(serverName);
    return ok;
}

void EnvIpcServer::respond(QUuid requestId, const QJsonObject& payload)
{
    QLocalSocket* s = m_pending.value(requestId, nullptr);
    if (!s) return;
    QJsonObject resp{ { "id", requestId.toString(QUuid::WithoutBraces) },
                      { "result", payload } };
    QByteArray data = QJsonDocument(resp).toJson(QJsonDocument::Compact);
    data.append('\n');
    s->write(data);
    s->flush();
    m_pending.remove(requestId);
}

void EnvIpcServer::onNewConnection()
{
    QLocalSocket* s = m_server.nextPendingConnection();
    if (!s) return;
    connect(s, &QLocalSocket::readyRead, this, &EnvIpcServer::onSocketReadyRead);
    connect(s, &QLocalSocket::disconnected, this, &EnvIpcServer::onSocketDisconnected);
    emit signalClientConnected(QString::number(reinterpret_cast<quintptr>(s)));
}

void EnvIpcServer::onSocketReadyRead()
{
    QLocalSocket* s = qobject_cast<QLocalSocket*>(sender());
    if (!s) return;
    while (s->canReadLine()) {
        QByteArray line = s->readLine().trimmed();
        QJsonParseError err{};
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            continue;
        }
        QJsonObject obj = doc.object();
        const QString idStr = obj.value("id").toString();
        QUuid reqId = QUuid::fromString(idStr);
        if (reqId.isNull() && !idStr.isEmpty() && !idStr.startsWith('{')) {
            reqId = QUuid::fromString(QStringLiteral("{%1}").arg(idStr));
        }
        const QString method = obj.value("method").toString();
        const QJsonObject params = obj.value("params").toObject();
        if (!reqId.isNull() && !method.isEmpty()) {
            m_pending.insert(reqId, s);
            emit signalRequest(method, params, reqId);
        }
    }
}

void EnvIpcServer::onSocketDisconnected()
{
    QLocalSocket* s = qobject_cast<QLocalSocket*>(sender());
    if (!s) return;
    emit signalClientDisconnected(QString::number(reinterpret_cast<quintptr>(s)));
    s->deleteLater();
}

