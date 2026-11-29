#pragma once
#include <QObject>
#include <QLocalSocket>
#include <QJsonArray>
#include <QJsonObject>
#include <QHash>
#include <QUuid>
#include <QString>
#include <functional>
#include "../instagent_export_globals.h"

class INSTAGENT_EXPORT EnvServiceClient : public QObject {
    Q_OBJECT
public:
    using Callback = std::function<void(const QJsonObject&)>;

    explicit EnvServiceClient(QObject* parent = nullptr);
    ~EnvServiceClient();

    static QString defaultServerName();

    bool connectToService(const QString& serverName = QString());
    bool connectToService(const QString& serverName, int timeoutMs);
    void ensureConnected(const QString& serverName = QString());
    bool isConnected() const;
    void poll(int maxWaitMs = 0);
    QUuid request(const QString& method, const QJsonObject& params, Callback cb);

    QUuid getWeather(double lat, double lon, double alt, Callback cb);
    QUuid getWeather(double lat,
                     double lon,
                     double alt,
                     double prevLat,
                     double prevLon,
                     Callback cb);
    QUuid setCustomWeather(const QString& areaId, const QJsonObject& model, Callback cb);
    QUuid getElevationAt(double lat, double lon, Callback cb);
    QUuid getElevationBatch(const QJsonArray& points,
                            int resolution,
                            quint64 tick,
                            Callback cb);
    QUuid prepareElevationArea(const QJsonObject& params, Callback cb);
    QUuid importHgtData(const QJsonObject& params, Callback cb);
    QUuid removeHgtData(const QJsonObject& params, Callback cb);
    QUuid queryHgtData(const QJsonObject& params, Callback cb);
    QUuid getBuildingsInArea(const QJsonObject& bbox, Callback cb);
    QUuid getHydroAt(double lat, double lon, Callback cb);
    QUuid checkCollision(const QJsonObject& geometry, const QJsonArray& types, Callback cb);
    QJsonObject requestSync(const QString& method, const QJsonObject& params, int timeoutMs);

signals:
    void signalConnected();
    void signalDisconnected();

private:
    QLocalSocket m_socket;
    QHash<QUuid, Callback> m_pending;
    QString m_server_name;

private slots:
    void onReadyRead();
    void onConnected();
    void onDisconnected();
};
