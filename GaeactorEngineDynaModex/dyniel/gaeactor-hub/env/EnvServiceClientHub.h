#pragma once
#include <QObject>
#include <QLocalSocket>
#include <QJsonObject>
#include <QJsonDocument>
#include <QString>

class EnvServiceClientHub : public QObject {
    Q_OBJECT
public:
    explicit EnvServiceClientHub(QObject* parent = nullptr);
    ~EnvServiceClientHub();

    static QString defaultServerName();

    bool connectToService(const QString& serverName = QString());
    QJsonObject requestSync(const QString& method, const QJsonObject& params, int timeoutMs);

private:
    QLocalSocket m_socket;
};
