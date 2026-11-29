#include "EnvironmentService.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QUuid>
#include <QFile>
#include <QJsonDocument>
#include <cmath>

namespace {

constexpr double kWeatherDistanceScale = 1.15;
constexpr double kBuildingDistanceScale = 1.35;

QString resolveServerName(const QString& serverName)
{
    const QString trimmed = serverName.trimmed();
    if (!trimmed.isEmpty()) {
        return trimmed;
    }

    const QString configured = QString::fromUtf8(qgetenv("GAEACTOR_ENV_SERVICE_NAME")).trimmed();
    return configured.isEmpty()
        ? QStringLiteral("gaeactor-env-svc")
        : configured;
}

bool readFiniteNumber(const QJsonObject& object, const QString& key, double& value)
{
    if (!object.contains(key)) {
        return false;
    }

    const QJsonValue jsonValue = object.value(key);
    if (jsonValue.isDouble()) {
        value = jsonValue.toDouble();
        return std::isfinite(value);
    }

    if (jsonValue.isString()) {
        bool ok = false;
        const double parsed = jsonValue.toString().trimmed().toDouble(&ok);
        if (!ok || !std::isfinite(parsed)) {
            return false;
        }
        value = parsed;
        return true;
    }

    return false;
}

}

// 构造：实例化提供者与碰撞引擎、通信适配器与IPC
EnvironmentService::EnvironmentService(QObject* parent)
    : QObject(parent)
{
    m_ipc.reset(new EnvIpcServer(this));
    m_weatherRt.reset(new WeatherProviderRt());
    m_weatherCustom.reset(new WeatherProviderCustom());
    m_elev.reset(new ElevationProvider());
    m_building.reset(new GeoJsonBuildingProvider());
    m_hydro.reset(new HydroProvider());
    m_collision.reset(new CollisionEngine());
    m_bus.reset(new GaeaCommAdapter());

    m_collision->setProviders(m_building.data(), m_elev.data());

    connect(m_ipc.data(), &EnvIpcServer::signalRequest,
            this, &EnvironmentService::onIpcRequest);
    connect(m_ipc.data(), &EnvIpcServer::signalClientConnected,
            this, &EnvironmentService::onIpcClientConnected);
    connect(m_ipc.data(), &EnvIpcServer::signalClientDisconnected,
            this, &EnvironmentService::onIpcClientDisconnected);
}

EnvironmentService::~EnvironmentService() = default;

void EnvironmentService::start(const QString& serverName)
{
    // 启动本地 IPC 服务并准备好路由
    m_ipc->start(resolveServerName(serverName));

    // 默认加载测试集中的建筑物数据
    // QString geoJsonPath = QStringLiteral("e:/Gaea/DynaModex/dyniel/gaeactor-environment-service/tests/chengdu_global_center_3000m.geojson");
    // if (QFile::exists(geoJsonPath)) {
    //     auto* geoJsonProvider = static_cast<GeoJsonBuildingProvider*>(m_building.data());
    //     if (!geoJsonProvider) {
    //         // If cast fails, it might be because BuildingProvider doesn't inherit QObject,
    //         // let's use static_cast if we are sure of the type.
    //         geoJsonProvider = static_cast<GeoJsonBuildingProvider*>(m_building.data());
    //     }
    //     if (geoJsonProvider && geoJsonProvider->loadFromFile(geoJsonPath)) {
    //         qDebug() << "[EnvService] Loaded default building data:" << geoJsonPath;
    //     }
    // }
}

// IPC 请求处理：按方法名分发
QJsonObject EnvironmentService::handleRequest(const QString& method, const QJsonObject& params)
{
    if (method == QStringLiteral("getWeather")) {
        const double lat = params.value("lat").toDouble();
        const double lon = params.value("lon").toDouble();
        const double alt = params.value("alt").toDouble();
        double prevLat = 0.0;
        double prevLon = 0.0;
        const bool hasPrevPath = (readFiniteNumber(params, QStringLiteral("prevLat"), prevLat)
                                  || readFiniteNumber(params, QStringLiteral("startLat"), prevLat))
            && (readFiniteNumber(params, QStringLiteral("prevLon"), prevLon)
                || readFiniteNumber(params, QStringLiteral("startLon"), prevLon));

        // QJsonObject rt = m_weatherRt->query(lat, lon, alt);
        QJsonObject custom = hasPrevPath
            ? m_weatherCustom->queryPath(prevLat, prevLon, lat, lon, alt)
            : m_weatherCustom->query(lat, lon, alt);

        // 聚合策略：自定义优先，其次实时
        QJsonObject result = custom;
        return result;
    }
    if (method == QStringLiteral("setCustomWeather")) {
        const QString areaId = params.value("areaId").toString();
        const QJsonObject model = params.value("model").toObject();
        const bool ok = m_weatherCustom->setCustom(areaId, model);
        if (ok) {
            m_bus->publishWeather(areaId, model);
        }
        return QJsonObject{ { "ok", ok } };
    }
    if (method == QStringLiteral("setCustomBuildings")) {
        const QString areaId = params.value("areaId").toString();
        const QJsonObject geoJson = params.value("geoJson").toObject();
        auto* geoJsonProvider = dynamic_cast<GeoJsonBuildingProvider*>(m_building.data());
        const bool ok = geoJsonProvider && geoJsonProvider->setCustom(areaId, geoJson);
        return QJsonObject{ { "ok", ok } };
    }
    if (method == QStringLiteral("getOverview")) {
        auto* geoJsonProvider = dynamic_cast<GeoJsonBuildingProvider*>(m_building.data());
        const int weatherCustomAreaCount = m_weatherCustom ? m_weatherCustom->areaCount() : 0;
        const int buildingFeatureCount = geoJsonProvider ? geoJsonProvider->featureCount() : 0;
        const int buildingAreaCount = geoJsonProvider ? geoJsonProvider->areaCount() : 0;
        QJsonObject result{
            { "ok", true },
            { "weatherCustomAreaCount", weatherCustomAreaCount },
            { "buildingFeatureCount", buildingFeatureCount },
            { "buildingAreaCount", buildingAreaCount }
        };
        const QJsonObject elevation = m_elev ? m_elev->diagnostics() : QJsonObject{};
        result.insert(QStringLiteral("elevation"), elevation);
        for (auto it = elevation.constBegin(); it != elevation.constEnd(); ++it) {
            result.insert(QStringLiteral("elevation.") + it.key(), it.value());
        }
        return result;
    }
    if (method == QStringLiteral("getElevationAt")) {
        const double lat = params.value("lat").toDouble();
        const double lon = params.value("lon").toDouble();
        return m_elev->query(lat, lon);
    }
    if (method == QStringLiteral("getElevationBatch")) {
        const int resolution = params.value("resolution").toInt(10);
        const bool allowStale = params.value("allow_stale").toBool(true);
        quint64 tick = 0;
        const QJsonValue tickValue = params.value("tick");
        if (tickValue.isString()) {
            bool ok = false;
            const quint64 parsed = tickValue.toString().toULongLong(&ok);
            if (ok) {
                tick = parsed;
            }
        } else if (tickValue.isDouble()) {
            tick = static_cast<quint64>(std::max(0.0, tickValue.toDouble()));
        }
        return m_elev->queryBatch(params.value("points").toArray(), resolution, tick, allowStale);
    }
    if (method == QStringLiteral("prepareElevationArea")) {
        return m_elev
            ? m_elev->prepareArea(params)
            : QJsonObject{ { "ok", false }, { "error", QStringLiteral("elevation_provider_unavailable") } };
    }
    if (method == QStringLiteral("getElevationDiagnostics")) {
        return QJsonObject{
            { "ok", true },
            { "elevation", m_elev ? m_elev->diagnostics() : QJsonObject{} }
        };
    }
    if (method == QStringLiteral("importHgtData")) {
        return m_elev
            ? m_elev->importHgtData(params)
            : QJsonObject{ { "ok", false }, { "error", QStringLiteral("elevation_provider_unavailable") } };
    }
    if (method == QStringLiteral("removeHgtData")) {
        return m_elev
            ? m_elev->removeHgtData(params)
            : QJsonObject{ { "ok", false }, { "error", QStringLiteral("elevation_provider_unavailable") } };
    }
    if (method == QStringLiteral("queryHgtData")) {
        return m_elev
            ? m_elev->queryHgtData(params)
            : QJsonObject{ { "ok", false }, { "error", QStringLiteral("elevation_provider_unavailable") } };
    }
    if (method == QStringLiteral("getBuildingsInArea")) {
        const QJsonObject bbox = params.value("bbox").toObject();
        return m_building->queryArea(bbox);
    }
    if (method == QStringLiteral("getPathAttenuation")) {
        const double startLat = params.value("startLat").toDouble();
        const double startLon = params.value("startLon").toDouble();
        const double endLat = params.value("endLat").toDouble();
        const double endLon = params.value("endLon").toDouble();

        const bool weatherHit = m_weatherCustom &&
                                m_weatherCustom->intersectsPath(startLat, startLon, endLat, endLon);
        auto* geoJsonProvider = dynamic_cast<GeoJsonBuildingProvider*>(m_building.data());
        const bool buildingHit = geoJsonProvider &&
                                 geoJsonProvider->intersectsPath(startLat, startLon, endLat, endLon);

        double distanceScale = 1.0;
        if (weatherHit) {
            distanceScale *= kWeatherDistanceScale;
        }
        if (buildingHit) {
            distanceScale *= kBuildingDistanceScale;
        }

        return QJsonObject{
            { "ok", true },
            { "distanceScale", distanceScale },
            { "weatherHit", weatherHit },
            { "buildingHit", buildingHit }
        };
    }
    if (method == QStringLiteral("getHydroAt")) {
        const double lat = params.value("lat").toDouble();
        const double lon = params.value("lon").toDouble();
        return m_hydro->query(lat, lon);
    }
    if (method == QStringLiteral("checkCollision")) {
        return m_collision->check(params);
    }
    return QJsonObject{ { "error", QStringLiteral("unknown_method") } };
}

void EnvironmentService::onIpcRequest(const QString& method, const QJsonObject& params, QUuid requestId)
{
    QJsonObject resp = handleRequest(method, params);
    m_ipc->respond(requestId, resp);
}

void EnvironmentService::onIpcClientConnected(const QString& name)
{
    Q_UNUSED(name);
}

void EnvironmentService::onIpcClientDisconnected(const QString& name)
{
    Q_UNUSED(name);
}
