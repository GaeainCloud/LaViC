#pragma once
#include <QObject>
#include <QSharedPointer>
#include <QString>
#include <QVariantMap>
#include "ipc/EnvIpcServer.h"
#include "providers/IWeatherProvider.h"
#include "providers/IElevationProvider.h"
#include "providers/IBuildingProvider.h"
#include "providers/IHydroProvider.h"
#include "providers/WeatherProviderRt.h"
#include "providers/WeatherProviderCustom.h"
#include "providers/ElevationProvider.h"
#include "providers/BuildingProvider.h"
#include "providers/GeoJsonBuildingProvider.h"
#include "providers/HydroProvider.h"
#include "collision/CollisionEngine.h"
#include "adapters/GaeaCommAdapter.h"

// 环境服务总控：管理各数据提供者、IPC路由与对外发布
class EnvironmentService : public QObject {
    Q_OBJECT
public:
    explicit EnvironmentService(QObject* parent = nullptr);
    ~EnvironmentService();

    // 启动服务（初始化IPC与提供者）
    void start(const QString& serverName = QString());

    // IPC 路由入口：根据方法名分发请求
    QJsonObject handleRequest(const QString& method, const QJsonObject& params);

private:
    QScopedPointer<EnvIpcServer> m_ipc;
    QSharedPointer<IWeatherProvider> m_weatherRt;
    QSharedPointer<WeatherProviderCustom> m_weatherCustom;
    QSharedPointer<IElevationProvider> m_elev;
    QSharedPointer<IBuildingProvider> m_building;
    QSharedPointer<IHydroProvider> m_hydro;
    QScopedPointer<CollisionEngine> m_collision;
    QScopedPointer<GaeaCommAdapter> m_bus;

private slots:
    // IPC 回调
    void onIpcRequest(const QString& method, const QJsonObject& params, QUuid requestId);
    void onIpcClientConnected(const QString& name);
    void onIpcClientDisconnected(const QString& name);
};
