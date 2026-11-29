#include "EnvServiceClient.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QElapsedTimer>
#include <QSignalBlocker>
#include <QByteArray>
#include <algorithm>

namespace {

QString resolveServerName(const QString& serverName)
{
    const QString trimmed = serverName.trimmed();
    return trimmed.isEmpty()
        ? EnvServiceClient::defaultServerName()
        : trimmed;
}

}

static QUuid parseUuidLoose(const QString& s)
{
    QUuid id = QUuid::fromString(s);
    if (!id.isNull()) return id;
    if (!s.isEmpty() && !s.startsWith('{')) {
        id = QUuid::fromString(QStringLiteral("{%1}").arg(s));
    }
    return id;
}

EnvServiceClient::EnvServiceClient(QObject* parent)
    : QObject(parent)
{
    connect(&m_socket, &QLocalSocket::readyRead, this, &EnvServiceClient::onReadyRead);
    connect(&m_socket, &QLocalSocket::connected, this, &EnvServiceClient::onConnected);
    connect(&m_socket, &QLocalSocket::disconnected, this, &EnvServiceClient::onDisconnected);
}

EnvServiceClient::~EnvServiceClient() = default;

QString EnvServiceClient::defaultServerName()
{
    const QString configured = QString::fromUtf8(qgetenv("GAEACTOR_ENV_SERVICE_NAME")).trimmed();
    return configured.isEmpty()
        ? QStringLiteral("gaeactor-env-svc")
        : configured;
}

bool EnvServiceClient::connectToService(const QString& serverName)
{
    return connectToService(serverName, 2000);
}

bool EnvServiceClient::connectToService(const QString& serverName, int timeoutMs)
{
    const QString resolved_server_name = resolveServerName(serverName);
    m_server_name = resolved_server_name;
    const int bounded_timeout_ms = std::max(0, timeoutMs);
    if (m_socket.state() == QLocalSocket::ConnectedState) {
        return true;
    }
    if (m_socket.state() == QLocalSocket::ConnectingState) {
        return m_socket.waitForConnected(bounded_timeout_ms);
    }
    m_socket.connectToServer(resolved_server_name);
    return m_socket.waitForConnected(bounded_timeout_ms);
}

void EnvServiceClient::ensureConnected(const QString& serverName)
{
    const QString resolved_server_name = resolveServerName(serverName);
    m_server_name = resolved_server_name;
    if (m_socket.state() != QLocalSocket::UnconnectedState) {
        return;
    }
    m_socket.connectToServer(resolved_server_name);
}

bool EnvServiceClient::isConnected() const
{
    return m_socket.state() == QLocalSocket::ConnectedState;
}

void EnvServiceClient::poll(int maxWaitMs)
{
    const int bounded_timeout_ms = std::max(0, maxWaitMs);
    if (m_socket.state() == QLocalSocket::ConnectingState) {
        m_socket.waitForConnected(bounded_timeout_ms);
    }

    if (m_socket.state() != QLocalSocket::ConnectedState) {
        return;
    }

    if (m_socket.bytesAvailable() <= 0) {
        m_socket.waitForReadyRead(bounded_timeout_ms);
    }
    onReadyRead();
}

QUuid EnvServiceClient::request(const QString& method, const QJsonObject& params, Callback cb)
{
    QUuid id = QUuid::createUuid();
    QJsonObject obj{
        { "id", id.toString(QUuid::WithoutBraces) },
        { "method", method },
        { "params", params }
    };
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    m_pending.insert(id, cb);
    m_socket.write(data);
    m_socket.flush();
    return id;
}

QUuid EnvServiceClient::getWeather(double lat, double lon, double alt, Callback cb)
{
    QJsonObject p{ { "lat", lat }, { "lon", lon }, { "alt", alt } };
    return request(QStringLiteral("getWeather"), p, cb);
}

QUuid EnvServiceClient::getWeather(double lat,
                                   double lon,
                                   double alt,
                                   double prevLat,
                                   double prevLon,
                                   Callback cb)
{
    QJsonObject p{
        { "lat", lat },
        { "lon", lon },
        { "alt", alt },
        { "prevLat", prevLat },
        { "prevLon", prevLon }
    };
    return request(QStringLiteral("getWeather"), p, cb);
}

QUuid EnvServiceClient::setCustomWeather(const QString& areaId, const QJsonObject& model, Callback cb)
{
    QJsonObject p{ { "areaId", areaId }, { "model", model } };
    return request(QStringLiteral("setCustomWeather"), p, cb);
}

QUuid EnvServiceClient::getElevationAt(double lat, double lon, Callback cb)
{
    QJsonObject p{ { "lat", lat }, { "lon", lon } };
    return request(QStringLiteral("getElevationAt"), p, cb);
}

QUuid EnvServiceClient::getElevationBatch(const QJsonArray& points,
                                          int resolution,
                                          quint64 tick,
                                          Callback cb)
{
    QJsonObject p{
        { "resolution", resolution },
        { "points", points },
        { "tick", QString::number(tick) }
    };
    return request(QStringLiteral("getElevationBatch"), p, cb);
}

QUuid EnvServiceClient::prepareElevationArea(const QJsonObject& params, Callback cb)
{
    return request(QStringLiteral("prepareElevationArea"), params, cb);
}

QUuid EnvServiceClient::importHgtData(const QJsonObject& params, Callback cb)
{
    return request(QStringLiteral("importHgtData"), params, cb);
}

QUuid EnvServiceClient::removeHgtData(const QJsonObject& params, Callback cb)
{
    return request(QStringLiteral("removeHgtData"), params, cb);
}

QUuid EnvServiceClient::queryHgtData(const QJsonObject& params, Callback cb)
{
    return request(QStringLiteral("queryHgtData"), params, cb);
}

QUuid EnvServiceClient::getBuildingsInArea(const QJsonObject& bbox, Callback cb)
{
    QJsonObject p{ { "bbox", bbox } };
    return request(QStringLiteral("getBuildingsInArea"), p, cb);
}

QUuid EnvServiceClient::getHydroAt(double lat, double lon, Callback cb)
{
    QJsonObject p{ { "lat", lat }, { "lon", lon } };
    return request(QStringLiteral("getHydroAt"), p, cb);
}

QUuid EnvServiceClient::checkCollision(const QJsonObject& geometry, const QJsonArray& types, Callback cb)
{
    QJsonObject p{ { "geometry", geometry }, { "types", types } };
    return request(QStringLiteral("checkCollision"), p, cb);
}

QJsonObject EnvServiceClient::requestSync(const QString& method, const QJsonObject& params, int timeoutMs)
{
    QUuid id = QUuid::createUuid();
    QJsonObject obj{
        { "id", id.toString(QUuid::WithoutBraces) },
        { "method", method },
        { "params", params }
    };
    QByteArray data = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    data.append('\n');
    QSignalBlocker blocker(&m_socket);
    m_socket.write(data);
    m_socket.flush();

    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        int remaining = timeoutMs - static_cast<int>(timer.elapsed());
        if (!m_socket.waitForReadyRead(remaining)) {
            break;
        }
        while (m_socket.canReadLine()) {
            QByteArray line = m_socket.readLine().trimmed();
            QJsonParseError err{};
            QJsonDocument doc = QJsonDocument::fromJson(line, &err);
            if (err.error != QJsonParseError::NoError || !doc.isObject()) {
                continue;
            }
            QJsonObject resp = doc.object();
            QUuid respId = parseUuidLoose(resp.value("id").toString());
            QJsonObject result = resp.value("result").toObject();
            if (respId == id) {
                return result;
            }
            auto it = m_pending.find(respId);
            if (it != m_pending.end()) {
                Callback cb = it.value();
                m_pending.erase(it);
                if (cb) cb(result);
            }
        }
    }
    return QJsonObject{};
}

void EnvServiceClient::onReadyRead()
{
    while (m_socket.canReadLine()) {
        QByteArray line = m_socket.readLine().trimmed();
        QJsonParseError err{};
        QJsonDocument doc = QJsonDocument::fromJson(line, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            continue;
        }
        QJsonObject obj = doc.object();
        QUuid id = parseUuidLoose(obj.value("id").toString());
        QJsonObject result = obj.value("result").toObject();
        auto it = m_pending.find(id);
        if (it != m_pending.end()) {
            Callback cb = it.value();
            m_pending.erase(it);
            if (cb) cb(result);
        }
    }
}

void EnvServiceClient::onConnected()
{
    emit signalConnected();
}

void EnvServiceClient::onDisconnected()
{
    m_pending.clear();
    emit signalDisconnected();
}
