
#include "AgentService.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "AosKernelCommon.h"
#include "../../configmanager.h"
#include "../../datadriver/driverpool.h"
#include "../../env/EnvServiceClientHub.h"
#include "InstagentScript/InstagentScriptBase.h"
#include "script/AgentHandle.h"
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <openssl/err.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QByteArray>
#include <QCoreApplication>
#include <QTextCodec>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QDateTime>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
namespace {

constexpr const char* kFixedHgtMountPath = "/home/lavic/core/serviceData/hgt";

struct WeatherCustomModelItem
{
    QString areaId;
    QJsonObject model;
};

struct EnvOverviewCache
{
    bool initialized = false;
    bool serviceConnected = false;
    bool overviewOk = false;
    QString errorMessage = QStringLiteral("pending_refresh");
    qint64 weatherCustomAreaCount = 0;
    qint64 buildingFeatureCount = 0;
    qint64 buildingAreaCount = 0;
    qint64 lastRefreshTsMs = 0;
    qint64 lastAttemptTsMs = 0;
};

EnvOverviewCache& envOverviewCache()
{
    static EnvOverviewCache cache;
    return cache;
}

std::mutex& envOverviewCacheMutex()
{
    static std::mutex mutex;
    return mutex;
}

std::atomic_bool& envOverviewRefreshInFlight()
{
    static std::atomic_bool inFlight{ false };
    return inFlight;
}

void refreshEnvOverviewAsyncIfNeeded()
{
    static constexpr qint64 kRefreshIntervalMs = 1000;
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();

    {
        std::lock_guard<std::mutex> lock(envOverviewCacheMutex());
        EnvOverviewCache& cache = envOverviewCache();
        if ((nowMs - cache.lastAttemptTsMs) < kRefreshIntervalMs) {
            return;
        }
        cache.lastAttemptTsMs = nowMs;
    }

    bool expected = false;
    if (!envOverviewRefreshInFlight().compare_exchange_strong(expected, true)) {
        return;
    }

    std::thread([]() {
        EnvOverviewCache next;
        next.initialized = true;
        next.errorMessage = QStringLiteral("ipc_connect_failed");
        next.lastAttemptTsMs = QDateTime::currentMSecsSinceEpoch();

        EnvServiceClientHub client;
        if (client.connectToService()) {
            next.serviceConnected = true;
            const QJsonObject result = client.requestSync(QStringLiteral("getOverview"), QJsonObject{}, 1000);
            next.overviewOk = result.value("ok").toBool(false);
            next.weatherCustomAreaCount = result.value("weatherCustomAreaCount").toVariant().toLongLong();
            next.buildingFeatureCount = result.value("buildingFeatureCount").toVariant().toLongLong();
            next.buildingAreaCount = result.value("buildingAreaCount").toVariant().toLongLong();
            if (next.overviewOk) {
                next.errorMessage.clear();
            } else {
                const QString error = result.value("error").toString().trimmed();
                next.errorMessage = error.isEmpty() ? QStringLiteral("env_overview_failed") : error;
            }
        }

        next.lastRefreshTsMs = QDateTime::currentMSecsSinceEpoch();
        next.lastAttemptTsMs = next.lastRefreshTsMs;

        {
            std::lock_guard<std::mutex> lock(envOverviewCacheMutex());
            envOverviewCache() = next;
        }

        envOverviewRefreshInFlight().store(false);
    }).detach();
}

EnvOverviewCache currentEnvOverviewCache()
{
    std::lock_guard<std::mutex> lock(envOverviewCacheMutex());
    return envOverviewCache();
}

QString normalizeAreaId(const QString& areaId, const QString& fallbackPrefix, int index)
{
    const QString normalized = areaId.trimmed();
    if (!normalized.isEmpty()) {
        return normalized;
    }
    return QString("%1_%2").arg(fallbackPrefix).arg(index);
}

QJsonDocument parseJson(const QString& text, QJsonParseError& error)
{
    error = QJsonParseError{};
    return QJsonDocument::fromJson(text.toUtf8(), &error);
}

QJsonObject parseJsonObjectString(const QString& text)
{
    if (text.trimmed().isEmpty()) {
        return QJsonObject{};
    }
    QJsonParseError err{};
    const QJsonDocument doc = parseJson(text, err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return QJsonObject{};
    }
    return doc.object();
}

QJsonArray closeRing(QJsonArray ring)
{
    if (ring.size() < 3) {
        return ring;
    }
    const QJsonArray first = ring.first().toArray();
    const QJsonArray last = ring.last().toArray();
    if (first.size() < 2 || last.size() < 2) {
        return ring;
    }
    const double firstLon = first.at(0).toDouble();
    const double firstLat = first.at(1).toDouble();
    const double lastLon = last.at(0).toDouble();
    const double lastLat = last.at(1).toDouble();
    if (std::fabs(firstLon - lastLon) > 1e-9 || std::fabs(firstLat - lastLat) > 1e-9) {
        ring.append(first);
    }
    return ring;
}

bool toLonLat(const QJsonValue& rawPoint, QJsonArray& outPoint)
{
    if (rawPoint.isArray()) {
        const QJsonArray arr = rawPoint.toArray();
        if (arr.size() >= 2 && arr.at(0).isDouble() && arr.at(1).isDouble()) {
            outPoint = QJsonArray{ arr.at(0).toDouble(), arr.at(1).toDouble() };
            return true;
        }
    }
    if (rawPoint.isObject()) {
        const QJsonObject obj = rawPoint.toObject();
        if (obj.contains("longitude") && obj.contains("latitude")) {
            outPoint = QJsonArray{
                obj.value("longitude").toDouble(),
                obj.value("latitude").toDouble()
            };
            return true;
        }
    }
    return false;
}

QString weatherAreaIdForItem(const QJsonObject& item, int index, const QString& preferredAreaId)
{
    const QString areaId = item.value("areaId").toString();
    if (!areaId.trimmed().isEmpty()) {
        return areaId.trimmed();
    }
    const QString modelSig = item.value("weatherModelSig").toString();
    if (!modelSig.trimmed().isEmpty()) {
        return modelSig.trimmed();
    }
    if (!preferredAreaId.trimmed().isEmpty()) {
        return preferredAreaId.trimmed();
    }
    return normalizeAreaId(QString(), QStringLiteral("weather_area"), index);
}

QJsonObject weatherTemplateToModel(const QJsonObject& item)
{
    if (item.value("geometry").isObject()) {
        return item;
    }
    const QJsonArray waypoints = item.value("waypoint").toArray();
    QJsonArray ring;
    for (const auto& pointVal : waypoints) {
        QJsonArray point;
        if (toLonLat(pointVal, point)) {
            ring.append(point);
        }
    }
    if (ring.size() < 3) {
        return QJsonObject{};
    }
    ring = closeRing(ring);

    QJsonObject properties;
    for (auto it = item.begin(); it != item.end(); ++it) {
        if (it.key() == "waypoint") {
            continue;
        }
        properties.insert(it.key(), it.value());
    }

    return QJsonObject{
        { "type", "Feature" },
        { "geometry", QJsonObject{
              { "type", "Polygon" },
              { "coordinates", QJsonArray{ ring } }
          } },
        { "properties", properties }
    };
}

bool extractWeatherItem(const QJsonObject& input,
                        int index,
                        const QString& preferredAreaId,
                        WeatherCustomModelItem& outItem,
                        QString& error)
{
    outItem.areaId = weatherAreaIdForItem(input, index, preferredAreaId);
    if (input.contains("model") && input.value("model").isObject()) {
        outItem.model = input.value("model").toObject();
    } else if (input.contains("modelJson") && input.value("modelJson").isString()) {
        outItem.model = parseJsonObjectString(input.value("modelJson").toString());
    } else {
        outItem.model = weatherTemplateToModel(input);
    }
    if (outItem.model.isEmpty()) {
        error = QStringLiteral("invalid_weather_model_%1").arg(index);
        return false;
    }
    return true;
}

bool parseWeatherCustomModelJson(const QString& modelJson,
                                 const QString& areaIdHint,
                                 QVector<WeatherCustomModelItem>& outItems,
                                 QString& error)
{
    outItems.clear();
    error.clear();

    if (modelJson.trimmed().isEmpty()) {
        error = QStringLiteral("empty_modelJson");
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = parseJson(modelJson, parseError);
    if (parseError.error != QJsonParseError::NoError) {
        error = QStringLiteral("invalid_modelJson");
        return false;
    }

    int itemIndex = 0;
    auto appendItem = [&](const QJsonObject& item, const QString& preferredAreaId, bool forceUniqueByIndex) -> bool {
        QString itemPreferredAreaId = preferredAreaId;
        if (forceUniqueByIndex && !itemPreferredAreaId.trimmed().isEmpty()) {
            itemPreferredAreaId = QString("%1_%2").arg(itemPreferredAreaId).arg(itemIndex);
        }
        WeatherCustomModelItem modelItem;
        if (!extractWeatherItem(item, itemIndex, itemPreferredAreaId, modelItem, error)) {
            return false;
        }
        outItems.push_back(modelItem);
        ++itemIndex;
        return true;
    };

    if (doc.isArray()) {
        const QJsonArray arr = doc.array();
        if (arr.isEmpty()) {
            error = QStringLiteral("empty_weather_array");
            return false;
        }
        for (const auto& val : arr) {
            if (!val.isObject()) {
                error = QStringLiteral("invalid_weather_item_%1").arg(itemIndex);
                return false;
            }
            if (!appendItem(val.toObject(), areaIdHint, true)) {
                return false;
            }
        }
        return true;
    }

    if (doc.isObject()) {
        const QJsonObject root = doc.object();
        if (root.value("weatherModels").isArray()) {
            const QString batchAreaId = root.value("areaId").toString().trimmed();
            const QString preferredAreaId = batchAreaId.isEmpty() ? areaIdHint : batchAreaId;
            const QJsonArray arr = root.value("weatherModels").toArray();
            if (arr.isEmpty()) {
                error = QStringLiteral("empty_weather_array");
                return false;
            }
            for (const auto& val : arr) {
                if (!val.isObject()) {
                    error = QStringLiteral("invalid_weather_item_%1").arg(itemIndex);
                    return false;
                }
                if (!appendItem(val.toObject(), preferredAreaId, true)) {
                    return false;
                }
            }
            return true;
        }

        if (!appendItem(root, areaIdHint, false)) {
            return false;
        }
        return true;
    }

    error = QStringLiteral("weather_payload_not_supported");
    return false;
}

QJsonValue normalizeCoordinateValue(const QJsonValue& value)
{
    if (value.isObject()) {
        const QJsonObject obj = value.toObject();
        if (obj.contains("longitude") && obj.contains("latitude")) {
            return QJsonArray{
                obj.value("longitude").toDouble(),
                obj.value("latitude").toDouble()
            };
        }
        return value;
    }
    if (!value.isArray()) {
        return value;
    }
    const QJsonArray input = value.toArray();
    QJsonArray output;
    for (const auto& v : input) {
        output.append(normalizeCoordinateValue(v));
    }
    return output;
}

QString inferGeometryType(const QJsonObject& geometry)
{
    const QString type = geometry.value("type").toString().trimmed();
    return type;
}

QJsonObject normalizeBuildingFeature(const QJsonObject& rawFeature)
{
    QJsonObject feature = rawFeature;
    if (feature.value("type").toString().trimmed().isEmpty()) {
        feature.insert("type", QStringLiteral("Feature"));
    }
    QJsonObject geometry = feature.value("geometry").toObject();
    if (!geometry.isEmpty()) {
        if (geometry.contains("coordinates")) {
            geometry.insert("coordinates", normalizeCoordinateValue(geometry.value("coordinates")));
        }
        const QString geometryType = inferGeometryType(geometry);
        if (!geometryType.isEmpty()) {
            geometry.insert("type", geometryType);
        }
        feature.insert("geometry", geometry);
    }
    QJsonObject properties = feature.value("properties").isObject()
        ? feature.value("properties").toObject()
        : QJsonObject{};
    if (!properties.contains("id") && feature.contains("id")) {
        properties.insert("id", feature.value("id"));
    }
    feature.insert("properties", properties);
    return feature;
}

QJsonObject buildFeatureCollection(const QJsonDocument& doc)
{
    if (doc.isArray()) {
        QJsonArray features;
        for (const auto& v : doc.array()) {
            if (!v.isObject()) {
                continue;
            }
            features.append(normalizeBuildingFeature(v.toObject()));
        }
        if (features.isEmpty()) {
            return QJsonObject{};
        }
        return QJsonObject{
            { "type", "FeatureCollection" },
            { "features", features }
        };
    }
    if (!doc.isObject()) {
        return QJsonObject{};
    }

    QJsonObject root = doc.object();
    const QString type = root.value("type").toString();
    if (type == "FeatureCollection" && root.value("features").isArray()) {
        QJsonArray features;
        for (const auto& v : root.value("features").toArray()) {
            if (!v.isObject()) {
                continue;
            }
            features.append(normalizeBuildingFeature(v.toObject()));
        }
        if (features.isEmpty()) {
            return QJsonObject{};
        }
        root.insert("features", features);
        root.insert("type", QStringLiteral("FeatureCollection"));
        return root;
    }

    if (type == "Feature" || root.value("geometry").isObject()) {
        return QJsonObject{
            { "type", "FeatureCollection" },
            { "features", QJsonArray{ normalizeBuildingFeature(root) } }
        };
    }

    return QJsonObject{};
}

bool validateBuildingFeatureCollection(const QJsonObject& featureCollection, QString& error)
{
    const QJsonArray features = featureCollection.value("features").toArray();
    if (features.isEmpty()) {
        error = QStringLiteral("invalid_building_geojson");
        return false;
    }

    for (int i = 0; i < features.size(); ++i) {
        const QJsonValue featureValue = features.at(i);
        if (!featureValue.isObject()) {
            error = QStringLiteral("invalid_building_feature_%1").arg(i);
            return false;
        }

        const QJsonObject feature = featureValue.toObject();
        const QJsonValue geometryValue = feature.value("geometry");
        if (!geometryValue.isObject()) {
            error = QStringLiteral("missing_building_geometry_%1").arg(i);
            return false;
        }

        const QJsonObject geometry = geometryValue.toObject();
        if (geometry.value("type").toString().trimmed().isEmpty()) {
            error = QStringLiteral("missing_building_geometry_type_%1").arg(i);
            return false;
        }
        if (!geometry.value("coordinates").isArray()) {
            error = QStringLiteral("missing_building_geometry_coordinates_%1").arg(i);
            return false;
        }
    }

    return true;
}

bool parseBuildingCustomGeoJson(const QString& geoJsonText,
                                const QString& areaIdHint,
                                QString& outAreaId,
                                QJsonObject& outGeoJson,
                                QString& error)
{
    outAreaId.clear();
    outGeoJson = QJsonObject{};
    error.clear();

    if (geoJsonText.trimmed().isEmpty()) {
        error = QStringLiteral("empty_geoJson");
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = parseJson(geoJsonText, parseError);
    if (parseError.error != QJsonParseError::NoError) {
        error = QStringLiteral("invalid_geoJson");
        return false;
    }

    outGeoJson = buildFeatureCollection(doc);

    if (outGeoJson.isEmpty() || !validateBuildingFeatureCollection(outGeoJson, error)) {
        if (error.isEmpty()) {
            error = QStringLiteral("invalid_building_geojson");
        }
        return false;
    }

    outAreaId = areaIdHint.trimmed();
    if (outAreaId.isEmpty() && doc.isObject()) {
        outAreaId = doc.object().value("areaId").toString().trimmed();
    }
    outAreaId = normalizeAreaId(outAreaId, QStringLiteral("building_area"), 0);
    return true;
}

oatpp::String toOatppString(const QString& value)
{
    return oatpp::String(value.toStdString().c_str());
}

bool callSetCustomWeather(EnvServiceClientHub& client, const QString& areaId, const QJsonObject& model, QString& error)
{
    QJsonObject params{
        { "areaId", areaId },
        { "model", model }
    };
    const QJsonObject result = client.requestSync(QStringLiteral("setCustomWeather"), params, 1000);
    const bool ok = result.value("ok").toBool(false);
    if (!ok) {
        const QString err = result.value("error").toString();
        error = err.isEmpty() ? QStringLiteral("env_service_rejected") : err;
    }
    return ok;
}

bool callSetCustomBuildings(EnvServiceClientHub& client, const QString& areaId, const QJsonObject& geoJson, QString& error)
{
    QJsonObject params{
        { "areaId", areaId },
        { "geoJson", geoJson }
    };
    const QJsonObject result = client.requestSync(QStringLiteral("setCustomBuildings"), params, 1000);
    const bool ok = result.value("ok").toBool(false);
    if (!ok) {
        const QString err = result.value("error").toString();
        error = err.isEmpty() ? QStringLiteral("env_service_rejected") : err;
    }
    return ok;
}

QString compactJson(const QJsonObject& object)
{
    return QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));
}

bool isValidLatLon(double lat, double lon)
{
    return std::isfinite(lat) && std::isfinite(lon)
        && lat >= -90.0 && lat <= 90.0
        && lon >= -180.0 && lon <= 180.0;
}

QString hgtTileNameFromLatLon(double lat, double lon)
{
    const int southLat = lat >= 90.0 ? 89 : static_cast<int>(std::floor(lat));
    const int westLon = lon >= 180.0 ? 179 : static_cast<int>(std::floor(lon));
    const QChar latHemisphere = southLat < 0 ? QChar('S') : QChar('N');
    const QChar lonHemisphere = westLon < 0 ? QChar('W') : QChar('E');
    return QStringLiteral("%1%2%3%4.hgt")
        .arg(latHemisphere)
        .arg(std::abs(southLat), 2, 10, QLatin1Char('0'))
        .arg(lonHemisphere)
        .arg(std::abs(westLon), 3, 10, QLatin1Char('0'));
}

QString firstImportError(const QJsonObject& result)
{
    const QString error = result.value(QStringLiteral("error")).toString().trimmed();
    if (!error.isEmpty()) {
        return error;
    }
    const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
    if (!errors.isEmpty()) {
        return errors.first().toObject().value(QStringLiteral("error")).toString();
    }
    return QString();
}

QString hgtMissingMessage(const QString& tile)
{
    return tile.isEmpty()
        ? QStringLiteral("对应高程文件不存在")
        : QStringLiteral("对应高程文件不存在: %1").arg(tile);
}

int hgtSamplesForSize(qint64 sizeBytes)
{
    if (sizeBytes == 1201LL * 1201LL * 2LL) {
        return 1201;
    }
    if (sizeBytes == 3601LL * 3601LL * 2LL) {
        return 3601;
    }
    return 0;
}

bool parseHgtTileFileName(const QString& fileName, int& southLat, int& westLon)
{
    const QString base = QFileInfo(fileName).completeBaseName().toUpper();
    if (base.size() != 7) {
        return false;
    }

    const QChar latHemisphere = base.at(0);
    const QChar lonHemisphere = base.at(3);
    if ((latHemisphere != QChar('N') && latHemisphere != QChar('S'))
        || (lonHemisphere != QChar('E') && lonHemisphere != QChar('W'))) {
        return false;
    }

    bool okLat = false;
    bool okLon = false;
    const int latValue = base.mid(1, 2).toInt(&okLat);
    const int lonValue = base.mid(4, 3).toInt(&okLon);
    if (!okLat || !okLon || latValue > 90 || lonValue > 180) {
        return false;
    }

    southLat = latHemisphere == QChar('S') ? -latValue : latValue;
    westLon = lonHemisphere == QChar('W') ? -lonValue : lonValue;
    return southLat >= -90 && southLat <= 89 && westLon >= -180 && westLon <= 179;
}

void applyHgtJsonToDto(const oatpp::Object<HgtFileDto>& file, const QJsonObject& tile)
{
    const QJsonObject bbox = tile.value(QStringLiteral("bbox")).toObject();

    file->tile = toOatppString(tile.value(QStringLiteral("tile")).toString());
    file->path = toOatppString(tile.value(QStringLiteral("path")).toString());
    file->fileName = toOatppString(tile.value(QStringLiteral("file_name")).toString());
    file->status = toOatppString(tile.value(QStringLiteral("status")).toString());
    file->loaded = tile.value(QStringLiteral("loaded")).toBool(false);
    file->southLat = tile.value(QStringLiteral("south_lat")).toInt(0);
    file->westLon = tile.value(QStringLiteral("west_lon")).toInt(0);
    file->samples = tile.value(QStringLiteral("samples")).toInt(0);
    file->sizeBytes = static_cast<v_int64>(tile.value(QStringLiteral("size_bytes")).toVariant().toLongLong());
    file->bboxSouth = bbox.value(QStringLiteral("south")).toDouble(0.0);
    file->bboxWest = bbox.value(QStringLiteral("west")).toDouble(0.0);
    file->bboxNorth = bbox.value(QStringLiteral("north")).toDouble(0.0);
    file->bboxEast = bbox.value(QStringLiteral("east")).toDouble(0.0);
}

oatpp::Object<HgtFileDto> hgtFileDtoFromJson(const QJsonObject& tile)
{
    auto file = HgtFileDto::createShared();
    applyHgtJsonToDto(file, tile);
    return file;
}

oatpp::Object<HgtFileDto> hgtFileDtoFromFile(const QFileInfo& fileInfo)
{
    auto file = HgtFileDto::createShared();
    int southLat = 0;
    int westLon = 0;
    const bool validName = parseHgtTileFileName(fileInfo.fileName(), southLat, westLon);
    const int samples = hgtSamplesForSize(fileInfo.size());
    const QString tileName = validName
        ? QFileInfo(fileInfo.fileName()).completeBaseName().toUpper() + QStringLiteral(".hgt")
        : fileInfo.fileName();

    file->tile = toOatppString(tileName);
    file->path = toOatppString(fileInfo.absoluteFilePath());
    file->fileName = toOatppString(fileInfo.fileName());
    file->status = toOatppString(validName
        ? (samples > 0 ? QStringLiteral("mounted") : QStringLiteral("invalid_size"))
        : QStringLiteral("invalid_name"));
    file->loaded = false;
    file->southLat = validName ? southLat : 0;
    file->westLon = validName ? westLon : 0;
    file->samples = samples;
    file->sizeBytes = static_cast<v_int64>(fileInfo.size());
    file->bboxSouth = validName ? southLat : 0.0;
    file->bboxWest = validName ? westLon : 0.0;
    file->bboxNorth = validName ? southLat + 1.0 : 0.0;
    file->bboxEast = validName ? westLon + 1.0 : 0.0;

    return file;
}

} // namespace

AgentService::AgentService()
{
    m_jsonmapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    m_jsonmapper->getSerializer()->getConfig()->useBeautifier = false;
}

AgentService::~AgentService()
{

}

oatpp::Object<AgentListDto> AgentService::inputAgentData(const oatpp::Object<AgentListDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentData(dto);
}

oatpp::Object<RuntimeReturnDto> AgentService::inputRuntimeData(const oatpp::Object<RuntimeDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputRuntimeData(dto);
}

oatpp::Object<ExperimentReturnDto> AgentService::inputExperimentConfig(const oatpp::Object<ExperimentConfigDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputExperimentConfig(dto);
}

oatpp::Object<DoctrinesConfigDto> AgentService::inputDoctrinesConfig(const oatpp::Object<DoctrinesConfigDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputDoctrinesConfig(dto);
}

oatpp::Object<ExperimentReturnDto> AgentService::inputExperimentStart(const oatpp::Object<ExperimentStartDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputExperimentStart(dto);
}

oatpp::Object<ExperimentDataReturnDto> AgentService::inputExperimentDataQuery(const oatpp::Object<ExperimentStartDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputExperimentDataQuery(dto);
}

oatpp::Object<FormationsListDto> AgentService::inputFormationsData(const oatpp::Object<FormationsListDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputFormationsData(dto);
}

oatpp::Object<ActionReturnDto> AgentService::inputAgentAction(const oatpp::Object<ActionDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent action data:"<<QString::fromStdString(result).toStdString()<<std::endl;
    return geactorhub::DriverPool::getInstance().inputAgentAction(dto,jsonobj);
}

oatpp::Object<TransReturnDto> AgentService::inputAgentInfoTrans(const oatpp::Object<TransDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentInfoTrans(dto);
}

oatpp::Object<TransTargetReturnDto> AgentService::inputAgentInfoTransTarget(const oatpp::Object<TransTargetDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentInfoTransTarget(dto);
}

oatpp::Object<RunningSpeedDto> AgentService::inputRunningSpeed(const oatpp::Object<RunningSpeedDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputRunningSpeed(dto);
}

oatpp::Object<PoiCmdDto> AgentService::inputPoiCmd(const oatpp::Object<PoiCmdDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputPoiCmd(dto);
}

static EVP_PKEY* load_private_key_from_pem(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return nullptr;
    QByteArray pem = f.readAll();
    BIO* bio = BIO_new_mem_buf(pem.constData(), pem.size());
    if (!bio) return nullptr;
    EVP_PKEY* pkey = PEM_read_bio_PrivateKey(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);
    return pkey;
}

static QString resolve_rsa_key_path(const oatpp::Object<PoiCmdRSADto>& dto)
{
    QString candidate;
    if (dto && dto->keyPath && dto->keyPath->length() > 0) {
        candidate = QString::fromStdString(dto->keyPath->c_str());
        if (QFile::exists(candidate)) return candidate;
    }
    {
        QByteArray env = qgetenv("GAEA_RSA_PRIVKEY");
        if (!env.isEmpty()) {
            candidate = QString::fromLocal8Bit(env);
            if (QFile::exists(candidate)) return candidate;
        }
    }
    {
        QByteArray cfgdir = qgetenv("GAEA_CFG_DIR");
        if (!cfgdir.isEmpty()) {
            candidate = QString::fromLocal8Bit(cfgdir) + "/rsa_private.pem";
            if (QFile::exists(candidate)) return candidate;
        }
    }
    {
        candidate = "/config/rsa_private.pem";
        if (QFile::exists(candidate)) return candidate;
    }
    {
        candidate = "/etc/gaeactor-hub/rsa_private.pem";
        if (QFile::exists(candidate)) return candidate;
    }
    candidate = QCoreApplication::applicationDirPath() + "/cfg/cfg/rsa_private.pem";
    return candidate;
}

static QByteArray rsa_decrypt_bytes(const QByteArray& cipher, EVP_PKEY* pkey, int padding_mode)
{
    if (!pkey) return QByteArray();
    RSA* rsa = EVP_PKEY_get1_RSA(pkey);
    if (!rsa) return QByteArray();
    QByteArray plain;
    plain.resize(RSA_size(rsa));
    int outlen = RSA_private_decrypt(cipher.size(),
                                     reinterpret_cast<const unsigned char*>(cipher.constData()),
                                     reinterpret_cast<unsigned char*>(plain.data()),
                                     rsa,
                                     padding_mode);
    RSA_free(rsa);
    if (outlen <= 0) return QByteArray();
    plain.resize(outlen);
    return plain;
}

oatpp::Object<PoiCmdDto> AgentService::inputPoiCmdRSA(const oatpp::Object<PoiCmdRSADto> &dto)
{
    QString keyPath = resolve_rsa_key_path(dto);
    int padding_mode = RSA_PKCS1_PADDING;
    if (dto->padding && dto->padding->length() > 0) {
        const QString padding = QString::fromStdString(dto->padding->c_str()).trimmed();
        if (padding.compare("OAEP", Qt::CaseInsensitive) == 0) padding_mode = RSA_PKCS1_OAEP_PADDING;
        else padding_mode = RSA_PKCS1_PADDING;
    }
    std::string payloadStr = dto->payload ? dto->payload->c_str() : std::string();
    QByteArray payloadBA = QByteArray::fromStdString(payloadStr);
    QByteArray cipher = QByteArray::fromBase64(payloadBA);
    EVP_PKEY* pkey = load_private_key_from_pem(keyPath);
    QByteArray plain = rsa_decrypt_bytes(cipher, pkey, padding_mode);
    if (pkey) EVP_PKEY_free(pkey);
    std::string jsonStr = !plain.isEmpty() ? plain.toStdString() : payloadStr;
    oatpp::Object<PoiCmdDto> cmdDto;
    try {
        cmdDto = m_jsonmapper->readFromString<oatpp::Object<PoiCmdDto>>(jsonStr.c_str());
    } catch (...) {
        cmdDto = PoiCmdDto::createShared();
    }
    return geactorhub::DriverPool::getInstance().inputPoiCmd(cmdDto);
}

oatpp::Object<AgentExecutorCatalogDto> AgentService::outputAgentExecutors()
{
    return geactorhub::DriverPool::getInstance().queryAgentExecutors();
}

oatpp::Object<AgentExecutorContractDto> AgentService::outputAgentExecutorContract(const oatpp::String& executorId)
{
    return geactorhub::DriverPool::getInstance().queryAgentExecutorContract(executorId);
}

oatpp::Object<AgentCommandValidateReturnDto> AgentService::inputAgentCommandValidate(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization)
{
    return geactorhub::DriverPool::getInstance().inputAgentCommandValidate(dto, authorization);
}

oatpp::Object<AgentCommandStatusDto> AgentService::inputAgentCommand(const oatpp::Object<AgentCommandDto>& dto, const oatpp::String& authorization)
{
    return geactorhub::DriverPool::getInstance().inputAgentCommand(dto, authorization);
}

oatpp::Object<AgentCommandStatusDto> AgentService::outputAgentCommandStatus(const oatpp::String& commandId, const oatpp::String& authorization)
{
    return geactorhub::DriverPool::getInstance().queryAgentCommandStatus(commandId, authorization);
}

oatpp::Object<AgentCommandEventsDto> AgentService::outputAgentCommandEvents(const oatpp::String& commandId, const oatpp::String& authorization)
{
    return geactorhub::DriverPool::getInstance().queryAgentCommandEvents(commandId, authorization);
}

oatpp::Object<AgentsDtDto> AgentService::inputAgentsDt(const oatpp::Object<AgentsDtDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentsDt(dto);
}

oatpp::Object<AgentSensingmeidaReturnDto> AgentService::inputAgentSensingmedia(const oatpp::Object<AgentSensingmeidaDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentSensingmedia(dto);
}

oatpp::Object<ScriptVersionDto> AgentService::inputScriptVersion(const oatpp::Object<ScriptVersionDto>& dto)
{
    iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE etype = iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK;
    switch (dto->versionCode)
    {
    case 1:etype = iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK; break;
    case 2:etype = iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT; break;
    default:
        break;
    }
    iagnt::InstagentScriptBase::set_script_version(etype);
    return dto;
}

oatpp::Object<ScriptContentDto> AgentService::updateScriptContent(const oatpp::Object<ScriptContentDto>& dto)
{
    return geactorhub::DriverPool::getInstance().updateScriptContent(dto);
}

oatpp::Object<ScriptDebugDto> AgentService::inputScriptDebug(const oatpp::Object<ScriptDebugDto>& dto)
{
    VariablesSpace::AgentHandleProcessorPool::instance().set_until_forward_custom_msgframe(dto->scriptDebugPrintMode);
    return dto;
}


oatpp::Object<ScriptContentDto> AgentService::outputScriptContent(const oatpp::Object<ScriptContentDto>& dto)
{
    return geactorhub::DriverPool::getInstance().outputScriptContent(dto);
}

oatpp::Object<ScriptVersionDto> AgentService::outputScriptVersion()
{
    auto _ScriptVersionDto = ScriptVersionDto::createShared();
    switch (iagnt::InstagentScriptBase::get_script_version())
    {
    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:_ScriptVersionDto->versionCode = 1; break;
    case iagnt::InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:_ScriptVersionDto->versionCode = 2; break;
    default:
        break;
    }
    return _ScriptVersionDto;
}




oatpp::Object<AgentsDtDto> AgentService::outputAgentsDt()
{
    return geactorhub::DriverPool::getInstance().outputAgentsDt();
}

oatpp::Object<AgentsLoadedInfosDto> AgentService::outputAgentLoadedInfosData()
{
    //std::cout<<"*************recv query AgentsLoadedInstancesDto"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryLoadAgentInfos();
}

oatpp::Object<AgentsLoadedInstancesDto> AgentService::outputAgentLoadedInstancesData()
{
    //std::cout<<"*************recv query AgentsLoadedInstancesDto"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryLoadInstances();
}

oatpp::Object<LoadedExperimentConfigsDto> AgentService::outputLoadedExperimentConfigs()
{
    return geactorhub::DriverPool::getInstance().queryLoadedExperimentConfigs();
}

oatpp::Object<patternAgentsLoadedInstancesDto> AgentService::outputPatternLoadedInstancesData()
{
    //std::cout<<"*************recv query PatternLoadedInstancesDataDto"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryPatternLoadedInstances();
}

oatpp::Object<RunningSpeedDto> AgentService::outputRunningSpeed()
{
    //std::cout<<"*************recv query RunningSpeedDto"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryRunningSpeed();
}

oatpp::Object<EventsNumDto> AgentService::outputEventsNum()
{
    //std::cout<<"*************recv query EventsNum"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryEventsNum();
}

oatpp::Object<AgentActionMetricsDto> AgentService::outputAgentActionMetrics()
{
    auto metrics = AgentActionMetricsDto::createShared();
    auto snapshot = geactorhub::DriverPool::getInstance().getHttpActionMetricsSnapshot();

    const uint64_t uptime_ms = (snapshot.now_ts_ms >= snapshot.metrics_begin_ts_ms)
            ? (snapshot.now_ts_ms - snapshot.metrics_begin_ts_ms)
            : 0;
    const uint64_t estimated_dropped = snapshot.overwrite_total;
    uint64_t estimated_inflight = 0;
    if(snapshot.input_total > (snapshot.processed_total + estimated_dropped))
    {
        estimated_inflight = snapshot.input_total - snapshot.processed_total - estimated_dropped;
    }

    auto age_or_invalid = [&](uint64_t last_ts_ms) -> v_int64 {
        if(last_ts_ms == 0 || snapshot.now_ts_ms < last_ts_ms)
        {
            return -1;
        }
        return static_cast<v_int64>(snapshot.now_ts_ms - last_ts_ms);
    };

    metrics->serviceUptimeMs = static_cast<v_int64>(uptime_ms);
    metrics->actionInputTotal = static_cast<v_int64>(snapshot.input_total);
    metrics->actionProcessedTotal = static_cast<v_int64>(snapshot.processed_total);
    metrics->actionOverwriteTotal = static_cast<v_int64>(snapshot.overwrite_total);
    metrics->actionEstimatedDroppedTotal = static_cast<v_int64>(estimated_dropped);
    metrics->actionEstimatedInflightTotal = static_cast<v_int64>(estimated_inflight);
    metrics->actionPendingAgents = static_cast<v_int64>(snapshot.pending_agents);
    metrics->actionCachedLatestAgents = static_cast<v_int64>(snapshot.latest_cache_agents);

    if(uptime_ms > 0)
    {
        metrics->actionInputAvgHz = (static_cast<v_float64>(snapshot.input_total) * 1000.0) / static_cast<v_float64>(uptime_ms);
        metrics->actionProcessedAvgHz = (static_cast<v_float64>(snapshot.processed_total) * 1000.0) / static_cast<v_float64>(uptime_ms);
    }
    else
    {
        metrics->actionInputAvgHz = 0.0;
        metrics->actionProcessedAvgHz = 0.0;
    }

    metrics->actionLastInputAgeMs = age_or_invalid(snapshot.last_input_ts_ms);
    metrics->actionLastProcessedAgeMs = age_or_invalid(snapshot.last_processed_ts_ms);
    metrics->processCtrlBusy = snapshot.process_ctrl_busy;

    metrics->envServiceConnected = false;
    metrics->envOverviewOk = false;
    metrics->envErrorMessage = "";
    metrics->envWeatherCustomAreaCount = static_cast<v_int64>(0);
    metrics->envBuildingFeatureCount = static_cast<v_int64>(0);
    metrics->envBuildingAreaCount = static_cast<v_int64>(0);

    refreshEnvOverviewAsyncIfNeeded();
    const EnvOverviewCache envCache = currentEnvOverviewCache();
    if (envCache.initialized) {
        metrics->envServiceConnected = envCache.serviceConnected;
        metrics->envOverviewOk = envCache.overviewOk;
        metrics->envWeatherCustomAreaCount = static_cast<v_int64>(envCache.weatherCustomAreaCount);
        metrics->envBuildingFeatureCount = static_cast<v_int64>(envCache.buildingFeatureCount);
        metrics->envBuildingAreaCount = static_cast<v_int64>(envCache.buildingAreaCount);
        if (!envCache.errorMessage.isEmpty()) {
            metrics->envErrorMessage = toOatppString(envCache.errorMessage);
        }
    } else {
        metrics->envErrorMessage = "pending_refresh";
    }

    return metrics;
}

oatpp::Object<AttachAgentsDto> AgentService::outputAttachAgents()
{
    //std::cout<<"*************recv query AttachAgents"<<std::endl;
    return geactorhub::DriverPool::getInstance().queryAttachAgents();
}


oatpp::Object<FormationsListDto> AgentService::outputFormations()
{
    //std::cout<<"*************recv query outputFormations"<<std::endl;
    return geactorhub::DriverPool::getInstance().outputFormations();
}

oatpp::Object<EdgeInfosDto> AgentService::outputEdgeInfos()
{
    return geactorhub::DriverPool::getInstance().outputEdgeInfos();
}

oatpp::Object<AgentRuntimeStateListDto> AgentService::outputAgentRuntimeState()
{
    return geactorhub::DriverPool::getInstance().queryAgentRuntimeState();
}

oatpp::Object<AgentRuntimeEventListDto> AgentService::outputAgentRuntimeEvents()
{
    return geactorhub::DriverPool::getInstance().queryAgentRuntimeEvents();
}

oatpp::Object<EdgeInfosQueryReturnDto> AgentService::inputEdgeInfosQuery(const oatpp::Object<EdgeInfosQueryDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputEdgeInfosQuery(dto);
}

oatpp::Object<EdgeInfosPathQueryReturnDto> AgentService::inputAgentToAgentPathQuery(const oatpp::Object<EdgeInfosPathQueryDto> &dto)
{
    return geactorhub::DriverPool::getInstance().inputAgentToAgentPathQuery(dto);
}

oatpp::Object<AgentsFormationsDto> AgentService::inputAgentsFormationsQuery(const oatpp::Object<AgentsFormationsQueryDto>& dto)
{
    //std::cout<<"*************recv query inputAgentsFormationsQuery"<<std::endl;
    return geactorhub::DriverPool::getInstance().inputAgentsFormationsQuery(dto);
}

oatpp::Object<FormationsListDto> AgentService::inputFormationsQuery(const oatpp::Object<FormationQueryDto>& dto)
{
    //std::cout<<"*************recv query inputFormationsQuery"<<std::endl;
    return geactorhub::DriverPool::getInstance().inputFormationsQuery(dto);
}


oatpp::Object<FormationAgentsDto> AgentService::inputFormationsAgentsQuery(const oatpp::Object<FormationQueryDto>& dto)
{
    //std::cout<<"*************recv query inputFormationsAgentsQuery"<<std::endl;
    return geactorhub::DriverPool::getInstance().inputFormationsAgentsQuery(dto);
}

oatpp::Object<FormationsAgentsChangeDto> AgentService::inputFormationsAgentsSet(const oatpp::Object<FormationsAgentsChangeDto> &dto)
{
    //std::cout<<"*************recv query inputFormationsAgentsSet"<<std::endl;
    return geactorhub::DriverPool::getInstance().inputFormationsAgentsSet(dto);
}


oatpp::Object<AgentQueryStatusDto> AgentService::inputAgentQueryRunning(const oatpp::Object<AgentQueryRunningDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent query running:"<<QString::fromStdString(result).toStdString()<<std::endl;

    return geactorhub::DriverPool::getInstance().queryAgentRunningStatus(dto);
}

oatpp::Object<AgentOperateReturnDto> AgentService::inputAgentOperate(const oatpp::Object<AgentOperateDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent operate data:"<<QString::fromStdString(result).toStdString()<<std::endl;
    return geactorhub::DriverPool::getInstance().inputAgentOperate(dto);
}

oatpp::Object<AgentRuntimeQueryReturnDto> AgentService::inputAgentRuntimeQuery(const oatpp::Object<AgentRuntimeQueryDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv agent runtime query data:"<<QString::fromStdString(result).toStdString()<<std::endl;
    return geactorhub::DriverPool::getInstance().inputAgentRuntimeQuery(dto);
}

oatpp::Object<SeningMediaQueryStatusReturnDto> AgentService::inputSensingMediaQuery(const oatpp::Object<SeningMediaQueryStatusDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv sensingmedia query data:"<<QString::fromStdString(result).toStdString()<<std::endl;
    return geactorhub::DriverPool::getInstance().inputSensingMediaQuery(dto);
}

oatpp::Object<EventsPageQueryReturnDto> AgentService::inputEventsPageQuery(const oatpp::Object<EventsPageQueryDto> &dto)
{
    auto result = m_jsonmapper->writeToString(dto);
    QJsonObject jsonobj  = aos::AosKernelCommon::string_to_json_object(QString::fromStdString(result));
    //std::cout<<"*************recv eventspage query data:"<<QString::fromStdString(result).toStdString()<<std::endl;
    return geactorhub::DriverPool::getInstance().inputEventsPageQuery(dto);
}

oatpp::Object<WeatherCustomReturnDto> AgentService::inputWeatherCustom(const oatpp::Object<WeatherCustomDto> &dto)
{
    auto ret = WeatherCustomReturnDto::createShared();
    ret->ok = false;
    ret->errorMessage = "";
    ret->areaId = dto && dto->areaId ? dto->areaId : "";

    const QString areaIdHint = dto && dto->areaId ? QString::fromStdString(dto->areaId->c_str()).trimmed() : QString();
    QString modelJson = dto && dto->modelJson ? QString::fromStdString(dto->modelJson->c_str()) : QString();
    QVector<WeatherCustomModelItem> items;
    QString errorMessage;
    if (!parseWeatherCustomModelJson(modelJson, areaIdHint, items, errorMessage)) {
        ret->errorMessage = toOatppString(errorMessage);
        return ret;
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    QStringList appliedAreaIds;
    bool ok = true;
    for (const auto& item : items) {
        if (!callSetCustomWeather(client, item.areaId, item.model, errorMessage)) {
            ok = false;
            break;
        }
        appliedAreaIds.append(item.areaId);
    }

    ret->ok = ok;
    if (!appliedAreaIds.isEmpty()) {
        ret->areaId = toOatppString(appliedAreaIds.join(","));
    } else {
        ret->areaId = "";
    }
    if (!ok) {
        ret->errorMessage = toOatppString(errorMessage.isEmpty() ? QStringLiteral("env_service_rejected") : errorMessage);
    }
    return ret;
}

oatpp::Object<BuildingCustomReturnDto> AgentService::inputBuildingCustom(const oatpp::Object<BuildingCustomDto> &dto)
{
    auto ret = BuildingCustomReturnDto::createShared();
    ret->ok = false;
    ret->errorMessage = "";
    ret->areaId = dto && dto->areaId ? dto->areaId : "";

    const QString areaIdHint = dto && dto->areaId ? QString::fromStdString(dto->areaId->c_str()).trimmed() : QString();
    QString geoJsonText = dto && dto->geoJson ? QString::fromStdString(dto->geoJson->c_str()) : QString();
    QString areaId;
    QJsonObject geoJsonObj;
    QString errorMessage;
    if (!parseBuildingCustomGeoJson(geoJsonText, areaIdHint, areaId, geoJsonObj, errorMessage)) {
        ret->errorMessage = toOatppString(errorMessage);
        return ret;
    }
    ret->areaId = toOatppString(areaId);

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const bool ok = callSetCustomBuildings(client, areaId, geoJsonObj, errorMessage);
    ret->ok = ok;
    if (!ok) {
        ret->errorMessage = toOatppString(errorMessage.isEmpty() ? QStringLiteral("env_service_rejected") : errorMessage);
    }
    return ret;
}

oatpp::Object<HgtImportReturnDto> AgentService::importHgtData(const oatpp::Object<HgtImportDto> &dto)
{
    auto ret = HgtImportReturnDto::createShared();
    ret->ok = false;
    ret->partial = false;
    ret->attemptedCount = 0;
    ret->importedCount = 0;
    ret->errorCount = 0;
    ret->errorMessage = "";
    ret->resultJson = "";

    QJsonObject params;
    const QString path = dto && dto->path ? QString::fromStdString(dto->path->c_str()).trimmed() : QString();
    if (!path.isEmpty()) {
        params.insert(QStringLiteral("path"), path);
    }

    QJsonArray paths;
    if (dto && dto->paths) {
        for (const oatpp::String& item : *dto->paths) {
            const QString itemPath = item ? QString::fromStdString(item->c_str()).trimmed() : QString();
            if (!itemPath.isEmpty()) {
                paths.append(itemPath);
            }
        }
    }
    if (!paths.isEmpty()) {
        params.insert(QStringLiteral("paths"), paths);
    }

    if (!params.contains(QStringLiteral("path")) && !params.contains(QStringLiteral("paths"))) {
        ret->errorMessage = "missing_path";
        return ret;
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject result = client.requestSync(QStringLiteral("importHgtData"), params, 30000);
    ret->ok = result.value(QStringLiteral("ok")).toBool(false);
    ret->partial = result.value(QStringLiteral("partial")).toBool(false);
    ret->attemptedCount = result.value(QStringLiteral("attempted_count")).toInt(0);
    ret->importedCount = result.value(QStringLiteral("imported_count")).toInt(0);
    ret->errorCount = result.value(QStringLiteral("error_count")).toInt(0);
    ret->resultJson = toOatppString(compactJson(result));
    if (!ret->ok) {
        const QString error = firstImportError(result);
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtRemoveReturnDto> AgentService::removeHgtData(const oatpp::Object<HgtRemoveDto> &dto)
{
    auto ret = HgtRemoveReturnDto::createShared();
    ret->ok = false;
    ret->removed = false;
    ret->tile = "";
    ret->errorMessage = "";
    ret->resultJson = "";

    QJsonObject params;
    QString tile;
    const QString path = dto && dto->path ? QString::fromStdString(dto->path->c_str()).trimmed() : QString();
    if (!path.isEmpty()) {
        params.insert(QStringLiteral("path"), path);
    } else {
        tile = dto && dto->tile ? QString::fromStdString(dto->tile->c_str()).trimmed() : QString();
        if (!tile.isEmpty()) {
            params.insert(QStringLiteral("tile"), tile);
        } else if (dto && dto->latitude && dto->longitude) {
            const double lat = dto->latitude.getValue(0.0);
            const double lon = dto->longitude.getValue(0.0);
            if (!isValidLatLon(lat, lon)) {
                ret->errorMessage = "invalid_latitude_or_longitude";
                return ret;
            }
            const int southLat = lat >= 90.0 ? 89 : static_cast<int>(std::floor(lat));
            const int westLon = lon >= 180.0 ? 179 : static_cast<int>(std::floor(lon));
            params.insert(QStringLiteral("south_lat"), southLat);
            params.insert(QStringLiteral("west_lon"), westLon);
            tile = hgtTileNameFromLatLon(lat, lon);
        }
    }

    if (params.isEmpty()) {
        ret->errorMessage = "missing_remove_selector";
        return ret;
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject result = client.requestSync(QStringLiteral("removeHgtData"), params, 5000);
    ret->ok = result.value(QStringLiteral("ok")).toBool(false);
    ret->removed = ret->ok;
    ret->resultJson = toOatppString(compactJson(result));
    if (result.value(QStringLiteral("removed")).isObject()) {
        tile = result.value(QStringLiteral("removed")).toObject().value(QStringLiteral("tile")).toString(tile);
    }
    ret->tile = toOatppString(tile);
    if (!ret->ok) {
        const QString error = result.value(QStringLiteral("error")).toString();
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtQueryReturnDto> AgentService::queryHgtData(const oatpp::Object<HgtQueryDto> &dto)
{
    auto ret = HgtQueryReturnDto::createShared();
    ret->ok = false;
    ret->tile = "";
    ret->errorMessage = "";
    ret->resultJson = "";

    if (!dto || !dto->latitude || !dto->longitude) {
        ret->errorMessage = "missing_latitude_or_longitude";
        return ret;
    }

    const double lat = dto->latitude.getValue(0.0);
    const double lon = dto->longitude.getValue(0.0);
    if (!isValidLatLon(lat, lon)) {
        ret->errorMessage = "invalid_latitude_or_longitude";
        return ret;
    }

    const QString expectedTile = hgtTileNameFromLatLon(lat, lon);
    ret->tile = toOatppString(expectedTile);

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        ret->errorMessage = "ipc_connect_failed";
        return ret;
    }

    const QJsonObject params{
        { "lat", lat },
        { "lon", lon }
    };
    const QJsonObject result = client.requestSync(QStringLiteral("getElevationAt"), params, 5000);
    ret->resultJson = toOatppString(compactJson(result));

    if (result.value(QStringLiteral("ok")).toBool(false)) {
        ret->ok = true;
        ret->height = result.value(QStringLiteral("elev_m")).toDouble(
            result.value(QStringLiteral("elev")).toDouble(0.0));
        const QString sourceTile = result.value(QStringLiteral("source_tile")).toString(
            result.value(QStringLiteral("source")).toString(expectedTile));
        ret->tile = toOatppString(sourceTile);
        return ret;
    }

    const QString error = result.value(QStringLiteral("error")).toString();
    if (error == QStringLiteral("no_tile") || error == QStringLiteral("no_hgt_dir")) {
        ret->errorMessage = toOatppString(hgtMissingMessage(expectedTile));
    } else {
        ret->errorMessage = toOatppString(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
    }
    return ret;
}

oatpp::Object<HgtListReturnDto> AgentService::listHgtData()
{
    auto ret = HgtListReturnDto::createShared();
    ret->ok = false;
    ret->mountPath = toOatppString(QString::fromLatin1(kFixedHgtMountPath));
    ret->fixedMountPath = toOatppString(QString::fromLatin1(kFixedHgtMountPath));
    ret->allCount = 0;
    ret->loadedCount = 0;
    ret->activeCount = 0;
    ret->maxLoadedCount = 0;
    ret->envServiceConnected = false;
    ret->loadedStateAvailable = false;
    ret->allHgtFiles = oatpp::Vector<oatpp::Object<HgtFileDto>>::createShared();
    ret->loadedHgtFiles = oatpp::Vector<oatpp::Object<HgtFileDto>>::createShared();
    ret->errorMessage = "";
    ret->resultJson = "";

    QStringList errors;
    QHash<QString, oatpp::Object<HgtFileDto>> filesByTile;
    QDir mountDir(QString::fromLatin1(kFixedHgtMountPath));
    if (mountDir.exists()) {
        const QFileInfoList files = mountDir.entryInfoList(
            QStringList{ QStringLiteral("*.hgt"), QStringLiteral("*.HGT") },
            QDir::Files | QDir::Readable,
            QDir::Name);
        for (const QFileInfo& fileInfo : files) {
            auto file = hgtFileDtoFromFile(fileInfo);
            ret->allHgtFiles->push_back(file);
            if (file && file->tile) {
                filesByTile.insert(QString::fromStdString(file->tile->c_str()).toUpper(), file);
            }
        }
    } else {
        errors.append(QStringLiteral("mount_path_not_found"));
    }

    EnvServiceClientHub client;
    if (!client.connectToService()) {
        errors.append(QStringLiteral("loaded_state_unavailable: ipc_connect_failed"));
    } else {
        ret->envServiceConnected = true;
        const QJsonObject result = client.requestSync(QStringLiteral("queryHgtData"), QJsonObject{}, 5000);
        ret->resultJson = toOatppString(compactJson(result));
        ret->loadedStateAvailable = result.value(QStringLiteral("ok")).toBool(false);

        const QJsonObject diagnostics = result.value(QStringLiteral("diagnostics")).toObject();
        const QString hgtDir = diagnostics.value(QStringLiteral("hgt_dir")).toString();
        const QString fixedHgtDir = diagnostics.value(QStringLiteral("fixed_hgt_dir")).toString();
        if (!hgtDir.isEmpty()) {
            ret->mountPath = toOatppString(hgtDir);
        }
        if (!fixedHgtDir.isEmpty()) {
            ret->fixedMountPath = toOatppString(fixedHgtDir);
        }
        ret->activeCount = diagnostics.value(QStringLiteral("active_tiles")).toInt(0);
        ret->maxLoadedCount = diagnostics.value(QStringLiteral("max_loaded_tiles")).toInt(0);

        const QJsonArray tiles = result.value(QStringLiteral("tiles")).toArray();
        for (const QJsonValue& value : tiles) {
            const QJsonObject tile = value.toObject();
            const QString tileKey = tile.value(QStringLiteral("tile")).toString().toUpper();
            auto file = filesByTile.value(tileKey);
            if (file) {
                applyHgtJsonToDto(file, tile);
            } else {
                file = hgtFileDtoFromJson(tile);
                ret->allHgtFiles->push_back(file);
                if (!tileKey.isEmpty()) {
                    filesByTile.insert(tileKey, file);
                }
            }
            if (tile.value(QStringLiteral("loaded")).toBool(false)) {
                ret->loadedHgtFiles->push_back(file);
            }
        }

        if (!ret->loadedStateAvailable) {
            const QString error = result.value(QStringLiteral("error")).toString();
            errors.append(error.isEmpty() ? QStringLiteral("env_service_rejected") : error);
        }
    }

    ret->allCount = static_cast<v_int32>(ret->allHgtFiles->size());
    ret->loadedCount = static_cast<v_int32>(ret->loadedHgtFiles->size());
    ret->ok = mountDir.exists() || ret->loadedStateAvailable;
    if (!errors.isEmpty()) {
        ret->errorMessage = toOatppString(errors.join(QStringLiteral("; ")));
    }
    return ret;
}

void AgentService::setDataCallback(http_receive_callback func)
{
    m_httpreceive_callback = std::move(func);
}

oatpp::Object<RuntimeControlDto> AgentService::inputRuntimeControl(const oatpp::Object<RuntimeControlDto>& dto, const oatpp::String& authorization) {
    return geactorhub::DriverPool::getInstance().inputRuntimeControl(dto, authorization);
}
oatpp::Object<RuntimeControlDto> AgentService::outputRuntimeCapabilities() {
    return geactorhub::DriverPool::getInstance().outputRuntimeCapabilities();
}
oatpp::Object<RuntimeControlDto> AgentService::outputRuntimeObservation(const oatpp::String& authorization) {
    return geactorhub::DriverPool::getInstance().outputRuntimeObservation(authorization);
}
oatpp::Object<RuntimeControlDto> AgentService::outputRuntimeEvents(const oatpp::String& after, const oatpp::String& limit, const oatpp::String& authorization) {
    return geactorhub::DriverPool::getInstance().outputRuntimeEvents(after, limit, authorization);
}
