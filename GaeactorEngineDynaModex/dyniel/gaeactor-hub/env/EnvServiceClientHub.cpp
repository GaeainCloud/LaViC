#include "EnvServiceClientHub.h"

namespace {

QString resolveServerName(const QString& serverName)
{
    const QString trimmed = serverName.trimmed();
    return trimmed.isEmpty()
        ? EnvServiceClientHub::defaultServerName()
        : trimmed;
}

}

EnvServiceClientHub::EnvServiceClientHub(QObject* parent)
    : QObject(parent)
{
}

EnvServiceClientHub::~EnvServiceClientHub() = default;

QString EnvServiceClientHub::defaultServerName()
{
    const QString configured = QString::fromUtf8(qgetenv("GAEACTOR_ENV_SERVICE_NAME")).trimmed();
    return configured.isEmpty()
        ? QStringLiteral("gaeactor-env-svc")
        : configured;
}

bool EnvServiceClientHub::connectToService(const QString& serverName)
{
    m_socket.connectToServer(resolveServerName(serverName));
    return m_socket.waitForConnected(500);
}

QJsonObject EnvServiceClientHub::requestSync(const QString& method, const QJsonObject& params, int timeoutMs)
{
    QUuid id = QUuid::createUuid();
    QJsonObject obj{ { "id", id.toString(QUuid::WithoutBraces) },
                     { "method", method },
                     { "params", params } };
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_socket.write(data);
    m_socket.flush();
    if (!m_socket.waitForReadyRead(timeoutMs)) {
        return QJsonObject{ { "ok", false }, { "error", QStringLiteral("timeout") } };
    }
    QByteArray line = m_socket.readLine().trimmed();
    QJsonParseError err{};
    QJsonDocument doc = QJsonDocument::fromJson(line, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return QJsonObject{ { "ok", false }, { "error", QStringLiteral("parse_error") } };
    }
    QJsonObject resp = doc.object();
    return resp.value("result").toObject();
}
