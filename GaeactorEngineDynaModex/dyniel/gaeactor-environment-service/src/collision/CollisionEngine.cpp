#include "CollisionEngine.h"
#include "../providers/IBuildingProvider.h"
#include "../providers/IElevationProvider.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QString>
#include <QReadWriteLock>
#include <QJsonDocument>

#include <geos/geom/GeometryFactory.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/CoordinateArraySequence.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/Point.h>
#include <geos/geom/Envelope.h>
#include <geos/index/ItemVisitor.h>
#include <geos/index/strtree/STRtree.h>

#include <geos/geom/prep/PreparedGeometryFactory.h>
#include <geos/geom/prep/PreparedGeometry.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace {

struct ObjectQuery {
    QString id;
    double lon = 0.0;
    double lat = 0.0;
    double alt = 0.0;
    double radius = 0.0;
    double warningRadius = 0.0;
    bool valid = false;
};

struct HitInfo {
    QString type;
    bool hit = false;
    bool warning = false;
    QString id;
    double distance = 0.0;
    double height = 0.0;
    double elev = 0.0;
};

struct ObjectResult {
    QString id;
    bool hit = false;
    bool warning = false;
    std::vector<HitInfo> hits;
};

static bool parseObjectQuery(const QJsonObject& jo, ObjectQuery& out)
{
    out = ObjectQuery{};
    out.id = jo.value("id").toString();
    out.warningRadius = jo.value("warningRadius").toDouble(0.0);
    if (jo.contains("lon") && jo.contains("lat")) {
        out.lon = jo.value("lon").toDouble();
        out.lat = jo.value("lat").toDouble();
        out.alt = jo.value("alt").toDouble(0.0);
        out.radius = jo.value("radius").toDouble(0.0);
        if (out.warningRadius <= 0) out.warningRadius = out.radius;
        out.valid = true;
        return true;
    }
    if (jo.contains("coordinates") && jo.value("coordinates").isArray()) {
        QJsonArray c = jo.value("coordinates").toArray();
        if (c.size() >= 2) {
            out.lon = c.at(0).toDouble();
            out.lat = c.at(1).toDouble();
            if (c.size() >= 3) out.alt = c.at(2).toDouble(0.0);
            out.radius = jo.value("radius").toDouble(0.0);
            if (out.warningRadius <= 0) out.warningRadius = out.radius;
            out.valid = true;
            return true;
        }
    }
    if (jo.contains("geometry") && jo.value("geometry").isObject()) {
        QJsonObject g = jo.value("geometry").toObject();
        if (g.value("type").toString() == QStringLiteral("Point") && g.value("coordinates").isArray()) {
            QJsonArray c = g.value("coordinates").toArray();
            if (c.size() >= 2) {
                out.lon = c.at(0).toDouble();
                out.lat = c.at(1).toDouble();
                out.alt = jo.value("alt").toDouble(0.0);
                out.radius = jo.value("radius").toDouble(0.0);
                if (out.warningRadius <= 0) out.warningRadius = out.radius;
                out.valid = true;
                return true;
            }
        }
    }
    return false;
}

static void lonLatToWebMercator(double lon, double lat, double& x, double& y)
{
    const double a = 20037508.34;
    x = lon * a / 180.0;

    // Clamp latitude to valid Web Mercator range (~85.05 degrees)
    if (lat > 85.0511) lat = 85.0511;
    if (lat < -85.0511) lat = -85.0511;

    double rad = (90.0 + lat) * M_PI / 360.0;
    y = std::log(std::tan(rad)) / (M_PI / 180.0);
    y = y * a / 180.0;
}

static std::unique_ptr<geos::geom::Geometry> buildGeometryFromGeoJson(const QJsonObject& geometry, const geos::geom::GeometryFactory& factory)
{
    const QString type = geometry.value("type").toString();
    QJsonValue coordsVal = geometry.value("coordinates");
    if (!coordsVal.isArray()) return nullptr;
    QJsonArray coords = coordsVal.toArray();
    if (type == QStringLiteral("Polygon")) {
        if (coords.isEmpty() || !coords.at(0).isArray()) return nullptr;
        QJsonArray ring = coords.at(0).toArray();
        std::vector<geos::geom::Coordinate> pts;
        pts.reserve(ring.size() + 1);
        for (const auto& pVal : ring) {
            QJsonArray p = pVal.toArray();
            if (p.size() < 2) continue;
            double lon = p.at(0).toDouble();
            double lat = p.at(1).toDouble();
            double x = 0.0, y = 0.0;
            lonLatToWebMercator(lon, lat, x, y);
            
            if (std::isnan(x) || std::isnan(y) || std::isinf(x) || std::isinf(y)) continue;

            // Remove consecutive duplicates and use explicit Z=0.0
            if (pts.empty() || !(pts.back().equals2D(geos::geom::Coordinate(x, y)))) {
                pts.emplace_back(x, y, 0.0);
            }
        }
        
        if (pts.size() < 3) return nullptr;
        if (!(pts.front() == pts.back())) pts.push_back(pts.front());
        if (pts.size() < 4) return nullptr;

        try {
            return factory.createPolygon(std::move(pts));
        } catch (...) {
            return nullptr;
        }
    }
    if (type == QStringLiteral("MultiPolygon")) {
        if (coords.isEmpty()) return nullptr;
        QJsonArray poly0 = coords.at(0).toArray();
        QJsonObject g2{ { "type", "Polygon" }, { "coordinates", poly0 } };
        return buildGeometryFromGeoJson(g2, factory);
    }
    return nullptr;
}

struct BuildingItem {
    QString id;
    double height = 0.0;
    geos::geom::Envelope env;
    std::unique_ptr<geos::geom::Geometry> footprint;
    std::unique_ptr<geos::geom::prep::PreparedGeometry> prepared;
};

struct CollectVisitor : public geos::index::ItemVisitor {
    std::vector<const BuildingItem*> items;
    void visitItem(void* item) override {
        items.push_back(reinterpret_cast<const BuildingItem*>(item));
    }
};

static QJsonObject makeBbox(double minLon, double minLat, double maxLon, double maxLat)
{
    return QJsonObject{
        { "minLon", minLon },
        { "minLat", minLat },
        { "maxLon", maxLon },
        { "maxLat", maxLat }
    };
}

} // namespace

struct CollisionEngine::Impl {
    IBuildingProvider* buildingProvider = nullptr;
    IElevationProvider* elevationProvider = nullptr;

    QReadWriteLock lock;
    geos::geom::Envelope lastEnv;
    std::vector<std::unique_ptr<BuildingItem>> buildings;
    std::unique_ptr<geos::index::strtree::STRtree> tree;

    static const geos::geom::GeometryFactory& factory()
    {
        static thread_local geos::geom::GeometryFactory::Ptr f = geos::geom::GeometryFactory::create();
        return *f;
    }

    void rebuildIndexIfNeeded(double minLon, double minLat, double maxLon, double maxLat)
    {
        if (!buildingProvider) return;
        
        geos::geom::Envelope currentEnv(minLon, maxLon, minLat, maxLat);
        if (!lastEnv.isNull() && lastEnv.contains(currentEnv)) {
            return;
        }

        // Expand query envelope by ~2km to avoid frequent rebuilds
        const double margin = 0.02; // ~2km
        lastEnv = currentEnv;
        lastEnv.expandBy(margin);

        QJsonObject queryBbox = makeBbox(lastEnv.getMinX(), lastEnv.getMinY(), lastEnv.getMaxX(), lastEnv.getMaxY());
        QJsonObject fc = buildingProvider->queryArea(queryBbox);
        QJsonArray features = fc.value("features").toArray();

        buildings.clear();
        tree.reset(new geos::index::strtree::STRtree());

        const auto& gf = factory();
        for (const auto& fVal : features) {
            QJsonObject feat = fVal.toObject();
            QJsonObject geom = feat.value("geometry").toObject();
            std::unique_ptr<geos::geom::Geometry> g = buildGeometryFromGeoJson(geom, gf);
            if (!g) continue;

            std::unique_ptr<BuildingItem> bi(new BuildingItem());
            bi->id = feat.value("id").toString();
            QJsonObject props = feat.value("properties").toObject();
            bi->height = props.value("height").toDouble(0.0);
            bi->footprint = std::move(g);
            bi->env = *bi->footprint->getEnvelopeInternal();
            
            // Optimization: Create PreparedGeometry for fast intersection tests
            bi->prepared = geos::geom::prep::PreparedGeometryFactory::prepare(bi->footprint.get());

            tree->insert(&bi->env, bi.get());
            buildings.emplace_back(std::move(bi));
        }
    }

    bool queryElevation(double lat, double lon, double& ground) const
    {
        ground = 0.0;
        if (!elevationProvider) return false;
        QJsonObject jo = elevationProvider->query(lat, lon);
        if (jo.value(QStringLiteral("ok")).isBool()
            && !jo.value(QStringLiteral("ok")).toBool()) {
            return false;
        }
        const QJsonValue elevValue = jo.value(QStringLiteral("elev"));
        if (!elevValue.isDouble() || !std::isfinite(elevValue.toDouble())) {
            return false;
        }
        ground = elevValue.toDouble();
        return true;
    }
    
    // Core check function for a single object, designed to be thread-safe
    ObjectResult checkOne(const ObjectQuery& obj, bool checkBuildings, bool checkTerrain) const
    {
        ObjectResult res;
        res.id = obj.id;

        double ground = 0.0;
        const bool hasGround = checkTerrain ? queryElevation(obj.lat, obj.lon, ground) : false;
        if (checkTerrain && hasGround) {
            double terrainDist = obj.alt - ground;
            if (terrainDist <= obj.radius) {
                res.hit = true;
                res.hits.push_back(HitInfo{ QStringLiteral("terrain"), true, false, QString(), terrainDist, 0.0, ground });
            } else if (terrainDist <= obj.warningRadius) {
                res.warning = true;
                res.hits.push_back(HitInfo{ QStringLiteral("terrain"), false, true, QString(), terrainDist, 0.0, ground });
            }
        }

        if (checkBuildings) {
            double px = 0.0, py = 0.0;
            lonLatToWebMercator(obj.lon, obj.lat, px, py);
            geos::geom::Coordinate pc(px, py);
            
            std::unique_ptr<geos::geom::Point> p(Impl::factory().createPoint(pc));

            geos::geom::Envelope searchEnv(px - obj.warningRadius, px + obj.warningRadius, py - obj.warningRadius, py + obj.warningRadius);

            CollectVisitor visitor;
            if (tree) {
                tree->query(&searchEnv, visitor);
            }
            
            for (const BuildingItem* bi : visitor.items) {
                if (!bi || !bi->footprint) continue;
                
                geos::geom::Envelope agentEnv(px - obj.warningRadius, px + obj.warningRadius, py - obj.warningRadius, py + obj.warningRadius);
                if (!bi->env.intersects(agentEnv)) continue;

                double top = ground + bi->height;
                bool isVertOverlap = (obj.alt >= (ground - obj.warningRadius)) && (obj.alt <= (top + obj.warningRadius));
                if (!isVertOverlap) continue;

                // Optimization: Use PreparedGeometry for fast HIT test (0 distance)
                if (bi->prepared && bi->prepared->contains(p.get())) {
                    bool isPhysicalHit = (obj.alt <= top + obj.radius); // Only hit if within vertical reach
                    bool isWarning = !isPhysicalHit; // If not physical hit, but horizontal contains + vertical overlap -> warning

                    if (isPhysicalHit) res.hit = true;
                    if (isWarning) res.warning = true;
                    
                    res.hits.push_back(HitInfo{ QStringLiteral("building"), isPhysicalHit, isWarning, bi->id, 0.0, bi->height, 0.0 });
                    continue;
                }

                double d = bi->footprint->distance(p.get());
                if (d > obj.warningRadius) continue;
                
                bool isPhysicalHit = (d <= obj.radius);
                bool isWarning = !isPhysicalHit && (d <= obj.warningRadius);

                if (isPhysicalHit) res.hit = true;
                if (isWarning) res.warning = true;

                res.hits.push_back(HitInfo{ QStringLiteral("building"), isPhysicalHit, isWarning, bi->id, d, bi->height, 0.0 });
            }
        }
        
        if (res.hit) res.warning = false;
        return res;
    }
};

CollisionEngine::CollisionEngine()
    : m_impl(new Impl())
{
}

CollisionEngine::~CollisionEngine() = default;

void CollisionEngine::setProviders(IBuildingProvider* building, IElevationProvider* elevation)
{
    QWriteLocker locker(&m_impl->lock);
    m_impl->buildingProvider = building;
    m_impl->elevationProvider = elevation;
    m_impl->lastEnv = geos::geom::Envelope();
    m_impl->buildings.clear();
    m_impl->tree.reset();
}

QJsonObject CollisionEngine::check(const QJsonObject& params)
{
    QJsonArray types = params.value("types").toArray();
    bool checkBuildings = false;
    bool checkTerrain = false;
    if (types.isEmpty()) {
        checkBuildings = true;
        checkTerrain = true;
    } else {
        for (const auto& tVal : types) {
            QString t = tVal.toString();
            if (t == QStringLiteral("building")) checkBuildings = true;
            if (t == QStringLiteral("terrain")) checkTerrain = true;
        }
    }

    std::vector<ObjectQuery> objects;
    if (params.contains("objects") && params.value("objects").isArray()) {
        QJsonArray arr = params.value("objects").toArray();
        objects.reserve(arr.size());
        for (const auto& v : arr) {
            ObjectQuery oq;
            if (parseObjectQuery(v.toObject(), oq) && oq.valid) {
                objects.push_back(oq);
            }
        }
    } else {
        ObjectQuery oq;
        if (parseObjectQuery(params, oq) || parseObjectQuery(QJsonObject{ { "geometry", params.value("geometry").toObject() }, { "radius", params.value("radius").toDouble(0.0) }, { "alt", params.value("alt").toDouble(0.0) } }, oq)) {
            if (oq.valid) objects.push_back(oq);
        }
    }

    if (objects.empty()) {
        return QJsonObject{ { "hit", false }, { "error", QStringLiteral("invalid_params") } };
    }

    // 1. Calculate combined BBox and rebuild index if needed
    double minLon = objects.front().lon, maxLon = objects.front().lon;
    double minLat = objects.front().lat, maxLat = objects.front().lat;
    double maxQueryR = 0.0;
    for (const auto& o : objects) {
        minLon = std::min(minLon, o.lon);
        maxLon = std::max(maxLon, o.lon);
        minLat = std::min(minLat, o.lat);
        maxLat = std::max(maxLat, o.lat);
        maxQueryR = std::max(maxQueryR, std::max(o.radius, o.warningRadius));
    }
    double marginDeg = maxQueryR / 111320.0;
    
    {
        QWriteLocker locker(&m_impl->lock);
        m_impl->rebuildIndexIfNeeded(minLon - marginDeg, minLat - marginDeg, maxLon + marginDeg, maxLat + marginDeg);
    }

    // 2. Collision Detection
    QReadLocker sharedLock(&m_impl->lock);
    
    std::vector<ObjectResult> results;
    results.reserve(objects.size());
    for (const auto& obj : objects) {
        results.push_back(m_impl->checkOne(obj, checkBuildings, checkTerrain));
    }

    // 3. Assemble results
    bool anyHit = false;
    QJsonArray objectResults;
    for (const auto& res : results) {
        anyHit = anyHit || res.hit;
        
        QJsonArray hitsArr;
        for (const auto& h : res.hits) {
            QJsonObject ho;
            ho["type"] = h.type;
            ho["hit"] = h.hit;
            ho["warning"] = h.warning;
            if (!h.id.isEmpty()) ho["id"] = h.id;
            ho["distance"] = h.distance;
            if (h.type == QStringLiteral("building")) ho["height"] = h.height;
            if (h.type == QStringLiteral("terrain")) ho["elev"] = h.elev;
            hitsArr.append(ho);
        }

        objectResults.append(QJsonObject{
            { "id", res.id },
            { "hit", res.hit },
            { "warning", res.warning },
            { "hits", hitsArr }
        });
    }

    if (params.contains("objects")) {
        return QJsonObject{ { "hit", anyHit }, { "objects", objectResults } };
    }
    return objectResults.isEmpty() ? QJsonObject{} : objectResults.at(0).toObject();
}
