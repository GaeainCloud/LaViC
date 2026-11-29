#include "WeatherProviderCustom.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <algorithm>
#include <cmath>

namespace {

struct LonLatPoint {
    double lon = 0.0;
    double lat = 0.0;
};

constexpr double kGeoEpsilon = 1e-9;

bool parseLonLatPoint(const QJsonValue& value, LonLatPoint& outPoint)
{
    if (!value.isArray()) {
        return false;
    }
    const QJsonArray point = value.toArray();
    if (point.size() < 2) {
        return false;
    }
    outPoint.lon = point.at(0).toDouble();
    outPoint.lat = point.at(1).toDouble();
    return true;
}

bool pointInRing(double lat, double lon, const QJsonArray& ring)
{
    int count = ring.size();
    bool inside = false;
    for (int i = 0, j = count - 1; i < count; j = i++) {
        LonLatPoint pi;
        LonLatPoint pj;
        if (!parseLonLatPoint(ring.at(i), pi) || !parseLonLatPoint(ring.at(j), pj)) {
            continue;
        }
        double lon_i = pi.lon;
        double lat_i = pi.lat;
        double lon_j = pj.lon;
        double lat_j = pj.lat;
        bool intersect = ((lat_i > lat) != (lat_j > lat)) &&
                         (lon < (lon_j - lon_i) * (lat - lat_i) / ((lat_j - lat_i) == 0.0 ? 1e-12 : (lat_j - lat_i)) + lon_i);
        if (intersect) inside = !inside;
    }
    return inside;
}

double crossProduct(const LonLatPoint& a, const LonLatPoint& b, const LonLatPoint& c)
{
    return (b.lon - a.lon) * (c.lat - a.lat) - (b.lat - a.lat) * (c.lon - a.lon);
}

bool isPointOnSegment(const LonLatPoint& point, const LonLatPoint& segStart, const LonLatPoint& segEnd)
{
    if (std::fabs(crossProduct(segStart, segEnd, point)) > kGeoEpsilon) {
        return false;
    }
    return point.lon <= std::max(segStart.lon, segEnd.lon) + kGeoEpsilon &&
           point.lon + kGeoEpsilon >= std::min(segStart.lon, segEnd.lon) &&
           point.lat <= std::max(segStart.lat, segEnd.lat) + kGeoEpsilon &&
           point.lat + kGeoEpsilon >= std::min(segStart.lat, segEnd.lat);
}

bool segmentsIntersect(const LonLatPoint& a1,
                       const LonLatPoint& a2,
                       const LonLatPoint& b1,
                       const LonLatPoint& b2)
{
    const double d1 = crossProduct(a1, a2, b1);
    const double d2 = crossProduct(a1, a2, b2);
    const double d3 = crossProduct(b1, b2, a1);
    const double d4 = crossProduct(b1, b2, a2);

    if (((d1 > kGeoEpsilon && d2 < -kGeoEpsilon) || (d1 < -kGeoEpsilon && d2 > kGeoEpsilon)) &&
        ((d3 > kGeoEpsilon && d4 < -kGeoEpsilon) || (d3 < -kGeoEpsilon && d4 > kGeoEpsilon))) {
        return true;
    }

    return (std::fabs(d1) <= kGeoEpsilon && isPointOnSegment(b1, a1, a2)) ||
           (std::fabs(d2) <= kGeoEpsilon && isPointOnSegment(b2, a1, a2)) ||
           (std::fabs(d3) <= kGeoEpsilon && isPointOnSegment(a1, b1, b2)) ||
           (std::fabs(d4) <= kGeoEpsilon && isPointOnSegment(a2, b1, b2));
}

bool containsPolygon(double lat, double lon, const QJsonArray& polygon)
{
    if (polygon.isEmpty()) return false;
    // outer ring at index 0
    QJsonArray outer = polygon.at(0).toArray();
    return pointInRing(lat, lon, outer);
}

bool segmentIntersectsRing(const LonLatPoint& startPoint, const LonLatPoint& endPoint, const QJsonArray& ring)
{
    if (ring.size() < 3) {
        return false;
    }
    if (pointInRing(startPoint.lat, startPoint.lon, ring) || pointInRing(endPoint.lat, endPoint.lon, ring)) {
        return true;
    }

    LonLatPoint prevPoint;
    bool prevOk = parseLonLatPoint(ring.at(ring.size() - 1), prevPoint);
    for (int i = 0; i < ring.size(); ++i) {
        LonLatPoint currentPoint;
        const bool currentOk = parseLonLatPoint(ring.at(i), currentPoint);
        if (!prevOk || !currentOk) {
            prevPoint = currentPoint;
            prevOk = currentOk;
            continue;
        }
        if (segmentsIntersect(startPoint, endPoint, prevPoint, currentPoint)) {
            return true;
        }
        prevPoint = currentPoint;
        prevOk = true;
    }
    return false;
}

bool containsByGeometry(double lat, double lon, const QJsonObject& geometry)
{
    QString type = geometry.value("type").toString();
    QJsonValue coordsVal = geometry.value("coordinates");
    if (!coordsVal.isArray()) return false;
    QJsonArray coords = coordsVal.toArray();
    if (type == "Polygon") return containsPolygon(lat, lon, coords);
    if (type == "MultiPolygon") {
        for (const QJsonValue& polygonValue : coords) {
            if (!polygonValue.isArray()) {
                continue;
            }
            if (containsPolygon(lat, lon, polygonValue.toArray())) {
                return true;
            }
        }
    }
    return false;
}

bool intersectsGeometryPath(const LonLatPoint& startPoint,
                            const LonLatPoint& endPoint,
                            const QJsonObject& geometry)
{
    const QString type = geometry.value("type").toString().trimmed();
    const QJsonArray coords = geometry.value("coordinates").toArray();
    if (coords.isEmpty()) {
        return false;
    }
    if (type == "Polygon") {
        return segmentIntersectsRing(startPoint, endPoint, coords.at(0).toArray());
    }
    if (type == "MultiPolygon") {
        for (const QJsonValue& polygonValue : coords) {
            const QJsonArray polygon = polygonValue.toArray();
            if (!polygon.isEmpty() && segmentIntersectsRing(startPoint, endPoint, polygon.at(0).toArray())) {
                return true;
            }
        }
    }
    return false;
}

QJsonObject featureForWeatherHit(const QString& areaId,
                                 const QJsonObject& model,
                                 double lat,
                                 double lon,
                                 double alt)
{
    QJsonObject properties;
    if (model.contains("properties") && model.value("properties").isObject()) {
        properties = model.value("properties").toObject();
    } else {
        properties = model;
    }
    properties.insert("ts", QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    properties.insert("areaId", areaId);
    properties.insert("alt", alt);

    QJsonObject geometry{
        { "type", "Point" },
        { "coordinates", QJsonArray{ lon, lat } }
    };
    return QJsonObject{
        { "type", "Feature" },
        { "id", QString("weather_custom_%1").arg(areaId) },
        { "geometry", geometry },
        { "geometry_name", "wkb_geometry" },
        { "properties", properties }
    };
}

} // namespace

QJsonObject WeatherProviderCustom::query(double lat, double lon, double alt)
{
    if (m_areaModels.isEmpty()) return QJsonObject{};
    for (auto it = m_areaModels.begin(); it != m_areaModels.end(); ++it) {
        const QString areaId = it.key();
        const QJsonObject model = it.value();
        bool covered = false;
        if (model.contains("geometry") && model.value("geometry").isObject()) {
            covered = containsByGeometry(lat, lon, model.value("geometry").toObject());
        }
        if (!covered) continue;

        return featureForWeatherHit(areaId, model, lat, lon, alt);
    }
    return QJsonObject{};
}

QJsonObject WeatherProviderCustom::queryPath(double startLat,
                                             double startLon,
                                             double endLat,
                                             double endLon,
                                             double alt)
{
    if (m_areaModels.isEmpty()) {
        return QJsonObject{};
    }

    const LonLatPoint startPoint{ startLon, startLat };
    const LonLatPoint endPoint{ endLon, endLat };
    for (auto it = m_areaModels.begin(); it != m_areaModels.end(); ++it) {
        const QString areaId = it.key();
        const QJsonObject model = it.value();
        if (!model.value("geometry").isObject()) {
            continue;
        }

        const QJsonObject geometry = model.value("geometry").toObject();
        const bool covered = containsByGeometry(endLat, endLon, geometry)
            || containsByGeometry(startLat, startLon, geometry)
            || intersectsGeometryPath(startPoint, endPoint, geometry);
        if (!covered) {
            continue;
        }

        return featureForWeatherHit(areaId, model, endLat, endLon, alt);
    }

    return QJsonObject{};
}

bool WeatherProviderCustom::setCustom(const QString& areaId, const QJsonObject& model)
{
    if (areaId.isEmpty()) return false;
    m_areaModels.insert(areaId, model);
    return true;
}

int WeatherProviderCustom::areaCount() const
{
    return m_areaModels.size();
}

bool WeatherProviderCustom::intersectsPath(double startLat, double startLon, double endLat, double endLon) const
{
    if (m_areaModels.isEmpty()) {
        return false;
    }

    const LonLatPoint startPoint{ startLon, startLat };
    const LonLatPoint endPoint{ endLon, endLat };
    for (auto it = m_areaModels.begin(); it != m_areaModels.end(); ++it) {
        const QJsonObject model = it.value();
        if (!model.value("geometry").isObject()) {
            continue;
        }
        if (intersectsGeometryPath(startPoint, endPoint, model.value("geometry").toObject())) {
            return true;
        }
    }
    return false;
}
