#include "../runtime-control/RuntimeControl.h"
#include "DynamicsBase.h"
#include "DynamicsSettings.h"
#include "Instagent.h"
#include "InstagentCommon.h"
#include "env/EnvServiceClient.h"
#include <QDebug>
#include <QDir>
#include <QJsonArray>
#include <QPointF>
#include <QSet>
#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <utility>
#include "InstagentWaypointPack.h"

namespace iagnt {

namespace {

constexpr double kMetersPerLatDegree = 111320.0;
constexpr double kMinCosLat = 1e-6;

struct CollisionBuildingFootprint {
    QString id;
    double height_m = 0.0;
    QVector<QPointF> ring_lonlat;
    double min_lon = 0.0;
    double max_lon = 0.0;
    double min_lat = 0.0;
    double max_lat = 0.0;
};

struct ClosestPointInfo {
    bool valid = false;
    double distance_m = std::numeric_limits<double>::infinity();
    double azimuth_deg = 0.0;
    QPointF closest_lonlat;
};

double clamp_latitude(double lat_deg)
{
    return std::max(-85.0, std::min(85.0, lat_deg));
}

double meters_per_lon_degree(double lat_deg)
{
    constexpr double kPi = 3.14159265358979323846;
    const double lat_rad = clamp_latitude(lat_deg) * kPi / 180.0;
    const double cos_lat = std::max(std::abs(std::cos(lat_rad)), kMinCosLat);
    return kMetersPerLatDegree * cos_lat;
}

double meters_to_lat_degree(double meters)
{
    return meters / kMetersPerLatDegree;
}

double meters_to_lon_degree(double meters, double lat_deg)
{
    return meters / meters_per_lon_degree(lat_deg);
}

qint64 make_cell_key(int gx, int gy)
{
    return (static_cast<qint64>(gx) << 32) ^ static_cast<quint32>(gy);
}

void update_bbox(double lon, double lat, double& min_lon, double& max_lon, double& min_lat, double& max_lat)
{
    min_lon = std::min(min_lon, lon);
    max_lon = std::max(max_lon, lon);
    min_lat = std::min(min_lat, lat);
    max_lat = std::max(max_lat, lat);
}

bool parse_ring_coordinates(const QJsonArray& ring, CollisionBuildingFootprint& footprint)
{
    if (ring.size() < 3) {
        return false;
    }

    footprint.ring_lonlat.clear();
    footprint.ring_lonlat.reserve(ring.size() + 1);

    bool bbox_initialized = false;
    for (const QJsonValue& point_val : ring) {
        double lon = 0.0;
        double lat = 0.0;
        bool point_ok = false;

        if (point_val.isArray()) {
            const QJsonArray point = point_val.toArray();
            if (point.size() >= 2) {
                lon = point.at(0).toDouble();
                lat = point.at(1).toDouble();
                point_ok = true;
            }
        } else if (point_val.isObject()) {
            const QJsonObject point = point_val.toObject();
            if (point.contains("longitude") && point.contains("latitude")) {
                lon = point.value("longitude").toDouble();
                lat = point.value("latitude").toDouble();
                point_ok = true;
            } else if (point.contains("lon") && point.contains("lat")) {
                lon = point.value("lon").toDouble();
                lat = point.value("lat").toDouble();
                point_ok = true;
            }
        }

        if (!point_ok) {
            continue;
        }
        footprint.ring_lonlat.append(QPointF(lon, lat));

        if (!bbox_initialized) {
            footprint.min_lon = footprint.max_lon = lon;
            footprint.min_lat = footprint.max_lat = lat;
            bbox_initialized = true;
        } else {
            update_bbox(lon, lat, footprint.min_lon, footprint.max_lon, footprint.min_lat, footprint.max_lat);
        }
    }

    if (footprint.ring_lonlat.size() < 3) {
        return false;
    }

    if (footprint.ring_lonlat.front() != footprint.ring_lonlat.back()) {
        footprint.ring_lonlat.append(footprint.ring_lonlat.front());
    }

    return true;
}

bool parse_building_footprints(const QJsonObject& feature, QVector<CollisionBuildingFootprint>& footprints)
{
    footprints.clear();

    const QJsonObject geometry = feature.value("geometry").toObject();
    const QString geo_type = geometry.value("type").toString().trimmed();
    const QJsonArray coordinates = geometry.value("coordinates").toArray();
    if (coordinates.isEmpty()) {
        return false;
    }

    const QString base_id = feature.value("id").toString();
    const double height_m = feature.value("properties").toObject().value("height").toDouble(0.0);

    if (geo_type.compare(QStringLiteral("Polygon"), Qt::CaseInsensitive) == 0) {
        const QJsonArray ring = coordinates.at(0).toArray();
        CollisionBuildingFootprint footprint;
        if (!parse_ring_coordinates(ring, footprint)) {
            return false;
        }
        footprint.id = base_id;
        footprint.height_m = height_m;
        footprints.append(std::move(footprint));
        return true;
    }

    if (geo_type.compare(QStringLiteral("MultiPolygon"), Qt::CaseInsensitive) == 0) {
        const bool need_suffix = coordinates.size() > 1;
        int component_index = 0;
        for (const QJsonValue& polygon_val : coordinates) {
            if (!polygon_val.isArray()) {
                ++component_index;
                continue;
            }
            const QJsonArray polygon = polygon_val.toArray();
            if (polygon.isEmpty()) {
                ++component_index;
                continue;
            }

            const QJsonArray ring = polygon.at(0).toArray();
            CollisionBuildingFootprint footprint;
            if (!parse_ring_coordinates(ring, footprint)) {
                ++component_index;
                continue;
            }

            if (need_suffix) {
                if (base_id.isEmpty()) {
                    footprint.id = QStringLiteral("multipolygon_%1").arg(component_index);
                } else {
                    footprint.id = QStringLiteral("%1#%2").arg(base_id).arg(component_index);
                }
            } else {
                footprint.id = base_id;
            }
            footprint.height_m = height_m;
            footprints.append(std::move(footprint));
            ++component_index;
        }
        return !footprints.isEmpty();
    }

    return false;
}

bool point_in_polygon_xy(const QVector<QPointF>& polygon, double px, double py)
{
    bool inside = false;
    const int n = polygon.size();
    if (n < 3) {
        return false;
    }

    for (int i = 0, j = n - 1; i < n; j = i++) {
        const double xi = polygon.at(i).x();
        const double yi = polygon.at(i).y();
        const double xj = polygon.at(j).x();
        const double yj = polygon.at(j).y();

        const bool intersects = ((yi > py) != (yj > py)) &&
                                (px < (xj - xi) * (py - yi) / ((yj - yi) + 1e-12) + xi);
        if (intersects) {
            inside = !inside;
        }
    }
    return inside;
}

double point_to_segment_distance_sq(double px, double py, double ax, double ay, double bx, double by)
{
    const double abx = bx - ax;
    const double aby = by - ay;
    const double apx = px - ax;
    const double apy = py - ay;
    const double ab2 = abx * abx + aby * aby;

    if (ab2 <= 1e-12) {
        const double dx = px - ax;
        const double dy = py - ay;
        return dx * dx + dy * dy;
    }

    const double t = std::max(0.0, std::min(1.0, (apx * abx + apy * aby) / ab2));
    const double cx = ax + t * abx;
    const double cy = ay + t * aby;
    const double dx = px - cx;
    const double dy = py - cy;
    return dx * dx + dy * dy;
}

double point_to_segment_distance_sq(double px,
                                    double py,
                                    double ax,
                                    double ay,
                                    double bx,
                                    double by,
                                    double& cx,
                                    double& cy)
{
    const double abx = bx - ax;
    const double aby = by - ay;
    const double apx = px - ax;
    const double apy = py - ay;
    const double ab2 = abx * abx + aby * aby;

    if (ab2 <= 1e-12) {
        cx = ax;
        cy = ay;
        const double dx = px - cx;
        const double dy = py - cy;
        return dx * dx + dy * dy;
    }

    const double t = std::max(0.0, std::min(1.0, (apx * abx + apy * aby) / ab2));
    cx = ax + t * abx;
    cy = ay + t * aby;
    const double dx = px - cx;
    const double dy = py - cy;
    return dx * dx + dy * dy;
}

double point_to_polygon_distance_m(const CollisionBuildingFootprint& building, double lon, double lat)
{
    if (building.ring_lonlat.size() < 3) {
        return std::numeric_limits<double>::infinity();
    }

    const double lon_scale = meters_per_lon_degree(lat);
    const double lat_scale = kMetersPerLatDegree;

    QVector<QPointF> polygon_xy;
    polygon_xy.reserve(building.ring_lonlat.size());
    for (const QPointF& p : building.ring_lonlat) {
        const double x = (p.x() - lon) * lon_scale;
        const double y = (p.y() - lat) * lat_scale;
        polygon_xy.append(QPointF(x, y));
    }

    if (point_in_polygon_xy(polygon_xy, 0.0, 0.0)) {
        return 0.0;
    }

    double min_d2 = std::numeric_limits<double>::infinity();
    const int n = polygon_xy.size();
    for (int i = 0; i < n; ++i) {
        const QPointF& a = polygon_xy.at(i);
        const QPointF& b = polygon_xy.at((i + 1) % n);
        min_d2 = std::min(min_d2, point_to_segment_distance_sq(0.0, 0.0, a.x(), a.y(), b.x(), b.y()));
    }

    return std::sqrt(min_d2);
}

ClosestPointInfo point_to_polygon_closest_info_m(const CollisionBuildingFootprint& building, double lon, double lat)
{
    ClosestPointInfo info;
    if (building.ring_lonlat.size() < 3) {
        return info;
    }

    const double lon_scale = meters_per_lon_degree(lat);
    const double lat_scale = kMetersPerLatDegree;

    QVector<QPointF> polygon_xy;
    polygon_xy.reserve(building.ring_lonlat.size());
    for (const QPointF& p : building.ring_lonlat) {
        const double x = (p.x() - lon) * lon_scale;
        const double y = (p.y() - lat) * lat_scale;
        polygon_xy.append(QPointF(x, y));
    }

    if (polygon_xy.size() < 2) {
        return info;
    }

    const bool inside = point_in_polygon_xy(polygon_xy, 0.0, 0.0);

    double best_d2 = std::numeric_limits<double>::infinity();
    double best_x = 0.0;
    double best_y = 0.0;
    for (int i = 0; i < polygon_xy.size() - 1; ++i) {
        const QPointF& a = polygon_xy.at(i);
        const QPointF& b = polygon_xy.at(i + 1);
        double cx = 0.0;
        double cy = 0.0;
        const double d2 = point_to_segment_distance_sq(0.0, 0.0, a.x(), a.y(), b.x(), b.y(), cx, cy);
        if (d2 < best_d2) {
            best_d2 = d2;
            best_x = cx;
            best_y = cy;
        }
    }

    if (!std::isfinite(best_d2)) {
        return info;
    }

    info.valid = true;
    info.distance_m = inside ? 0.0 : std::sqrt(best_d2);
    info.closest_lonlat = QPointF(lon + best_x / lon_scale, lat + best_y / lat_scale);

    if (std::abs(best_x) < 1e-9 && std::abs(best_y) < 1e-9) {
        info.azimuth_deg = 0.0;
    } else {
        constexpr double kRad2Deg = 57.2957795130823208768;
        double az = std::atan2(best_x, best_y) * kRad2Deg;
        if (az < 0.0) {
            az += 360.0;
        }
        info.azimuth_deg = az;
    }
    return info;
}

} // namespace

struct CollisionRuntimeContext {
    bool enabled = false;
    double check_hz = 10.0;
    double radius_m = 3.0;
    double warning_radius_m = 30.0;
    double query_range_m = 1500.0;
    double cell_size_m = 80.0;
    bool use_fixed_test_point = false;
    double fixed_test_lon = 0.0;
    double fixed_test_lat = 0.0;
    double fixed_test_hgt = 0.0;

    double next_check_sim_t = 0.0;
    double next_connect_retry_sim_t = 0.0;

    bool env_connected = false;
    std::unique_ptr<EnvServiceClient> env_client;

    bool cache_valid = false;
    double cache_min_lon = 0.0;
    double cache_max_lon = 0.0;
    double cache_min_lat = 0.0;
    double cache_max_lat = 0.0;
    double cell_lon_deg = 0.0;
    double cell_lat_deg = 0.0;

    QVector<CollisionBuildingFootprint> buildings;
    std::unordered_map<qint64, QVector<int>> spatial_cells;
};

std::mutex g_collision_ctx_mutex;
std::unordered_map<const DynamicsBase*, std::unique_ptr<CollisionRuntimeContext>> g_collision_ctx_map;

CollisionRuntimeContext* ensure_collision_ctx(const DynamicsBase* dyn)
{
    std::lock_guard<std::mutex> lock(g_collision_ctx_mutex);
    auto& slot = g_collision_ctx_map[dyn];
    if (!slot) {
        slot = std::make_unique<CollisionRuntimeContext>();
    }
    return slot.get();
}

void erase_collision_ctx(const DynamicsBase* dyn)
{
    std::lock_guard<std::mutex> lock(g_collision_ctx_mutex);
    g_collision_ctx_map.erase(dyn);
}

/**
 * @brief 生成用于日志输出的实体标识字符串。
 * @param dyn 动力学对象指针。
 * @return 若实体有效则返回 agentId 字符串，否则返回 "unknown"。
 */
/**
 * @brief Build the agent id string used in collision logs.
 * @param dyn Pointer to the dynamics object.
 * @return Agent id string, or "unknown" if unavailable.
 */
QString collision_agent_id(const DynamicsBase* dyn)
{
    if (!dyn || !dyn->agent()) {
        return QStringLiteral("unknown");
    }
    return QString::number(static_cast<qulonglong>(dyn->agent()->agentId()));
}

/**
 * @brief 判断碰撞缓存结构是否已完成初始化且字段有效。
 * @param ctx 碰撞运行时上下文。
 * @return true 表示缓存结构有效；false 表示仍需重建缓存。
 */
/**
 * @brief Check whether collision cache metadata is initialized and valid.
 * @param ctx Collision runtime context.
 * @return true if cache bounds/cell metadata can be used safely.
 */
bool is_collision_cache_ready(const CollisionRuntimeContext& ctx)
{
    if (!ctx.cache_valid) {
        return false;
    }
    if (!(ctx.cell_lon_deg > 0.0) || !(ctx.cell_lat_deg > 0.0)) {
        return false;
    }
    if (!std::isfinite(ctx.cache_min_lon) || !std::isfinite(ctx.cache_max_lon) ||
        !std::isfinite(ctx.cache_min_lat) || !std::isfinite(ctx.cache_max_lat)) {
        return false;
    }
    if (!(ctx.cache_max_lon > ctx.cache_min_lon) || !(ctx.cache_max_lat > ctx.cache_min_lat)) {
        return false;
    }
    return true;
}

/**
 * @brief 判断当前位置是否接近缓存边界，从而触发缓存刷新。
 * @param ctx 碰撞运行时上下文。
 * @param lon 当前经度。
 * @param lat 当前纬度。
 * @return true 表示需要刷新缓存；false 表示可继续使用现有缓存。
 */
/**
 * @brief Decide whether cache should be refreshed for current position.
 * @param ctx Collision runtime context.
 * @param lon Current longitude.
 * @param lat Current latitude.
 * @return true when cache is invalid or current position is near cache edge.
 */
bool should_refresh_collision_cache(const CollisionRuntimeContext& ctx, double lon, double lat)
{
    if (!is_collision_cache_ready(ctx)) {
        return true;
    }

    const double lon_span = ctx.cache_max_lon - ctx.cache_min_lon;
    const double lat_span = ctx.cache_max_lat - ctx.cache_min_lat;
    const double lon_margin = lon_span * 0.2;
    const double lat_margin = lat_span * 0.2;

    return lon <= (ctx.cache_min_lon + lon_margin) ||
           lon >= (ctx.cache_max_lon - lon_margin) ||
           lat <= (ctx.cache_min_lat + lat_margin) ||
           lat >= (ctx.cache_max_lat - lat_margin);
}

/**
 * @brief 通过环境服务拉取建筑数据并重建网格缓存。
 * @param dyn 动力学对象，用于日志和实体信息。
 * @param ctx 碰撞运行时上下文。
 * @param lon 当前经度（用于构造查询 bbox 中心）。
 * @param lat 当前纬度（用于构造查询 bbox 中心）。
 * @param sim_time 当前仿真时间，用于连接失败后的重试时刻。
 * @return true 表示缓存重建成功；false 表示本次重建失败。
 */
/**
 * @brief Pull building data from env service and rebuild spatial cache.
 * @param dyn Dynamics instance used for log context.
 * @param ctx Collision runtime context to be updated.
 * @param lon Current longitude as query center.
 * @param lat Current latitude as query center.
 * @param sim_time Current simulation time, used for retry scheduling.
 * @return true if cache rebuilt successfully.
 */
bool rebuild_collision_cache(DynamicsBase* dyn,
                             CollisionRuntimeContext& ctx,
                             double lon,
                             double lat,
                             double sim_time)
{
    auto should_abort_step = [dyn]() {
        return dyn && dyn->agent() && dyn->agent()->should_abort_current_step();
    };
    auto abort_rebuild = [&ctx]() {
        ctx.cache_valid = false;
        ctx.buildings.clear();
        ctx.spatial_cells.clear();
        return false;
    };

    const double query_lon_deg = meters_to_lon_degree(ctx.query_range_m, lat);
    const double query_lat_deg = meters_to_lat_degree(ctx.query_range_m);

    QJsonObject bbox;
    bbox.insert("minLon", lon - query_lon_deg);
    bbox.insert("maxLon", lon + query_lon_deg);
    bbox.insert("minLat", lat - query_lat_deg);
    bbox.insert("maxLat", lat + query_lat_deg);

    QJsonObject req_params;
    req_params.insert("bbox", bbox);

    if (should_abort_step()) {
        return abort_rebuild();
    }

    const QJsonObject fc = ctx.env_client->requestSync("getBuildingsInArea", req_params, 1200);
    if (should_abort_step()) {
        return abort_rebuild();
    }
    if (!fc.contains("features") || !fc.value("features").isArray()) {
        ctx.env_connected = false;
        ctx.next_connect_retry_sim_t = sim_time + 2.0;
        ctx.cache_valid = false;
        return false;
    }
    const QJsonArray features = fc.value("features").toArray();

    ctx.buildings.clear();
    ctx.buildings.reserve(features.size());
    for (const QJsonValue& feature_val : features) {
        if (should_abort_step()) {
            return abort_rebuild();
        }
        if (!feature_val.isObject()) {
            continue;
        }
        QVector<CollisionBuildingFootprint> parsed_footprints;
        if (!parse_building_footprints(feature_val.toObject(), parsed_footprints)) {
            continue;
        }
        for (auto& footprint : parsed_footprints) {
            ctx.buildings.append(std::move(footprint));
        }
    }

    ctx.cache_min_lon = lon - query_lon_deg;
    ctx.cache_max_lon = lon + query_lon_deg;
    ctx.cache_min_lat = lat - query_lat_deg;
    ctx.cache_max_lat = lat + query_lat_deg;
    ctx.cell_lon_deg = std::max(meters_to_lon_degree(ctx.cell_size_m, lat), 1e-6);
    ctx.cell_lat_deg = std::max(meters_to_lat_degree(ctx.cell_size_m), 1e-6);

    ctx.spatial_cells.clear();
    for (int idx = 0; idx < ctx.buildings.size(); ++idx) {
        if (should_abort_step()) {
            return abort_rebuild();
        }
        const auto& b = ctx.buildings.at(idx);
        const int gx0 = static_cast<int>(std::floor((b.min_lon - ctx.cache_min_lon) / ctx.cell_lon_deg));
        const int gx1 = static_cast<int>(std::floor((b.max_lon - ctx.cache_min_lon) / ctx.cell_lon_deg));
        const int gy0 = static_cast<int>(std::floor((b.min_lat - ctx.cache_min_lat) / ctx.cell_lat_deg));
        const int gy1 = static_cast<int>(std::floor((b.max_lat - ctx.cache_min_lat) / ctx.cell_lat_deg));
        for (int gx = gx0; gx <= gx1; ++gx) {
            for (int gy = gy0; gy <= gy1; ++gy) {
                ctx.spatial_cells[make_cell_key(gx, gy)].append(idx);
            }
        }
    }

    ctx.cache_valid = true;
    return true;
}

/**
 * @brief 从给定网格窗口收集候选建筑索引。
 * @param ctx 碰撞运行时上下文。
 * @param gx0 网格 x 最小索引（含）。
 * @param gx1 网格 x 最大索引（含）。
 * @param gy0 网格 y 最小索引（含）。
 * @param gy1 网格 y 最大索引（含）。
 * @param out_candidates 输出候选索引集合。
 */
/**
 * @brief Collect candidate building indexes from a grid window.
 * @param ctx Collision runtime context.
 * @param gx0 Min grid x index (inclusive).
 * @param gx1 Max grid x index (inclusive).
 * @param gy0 Min grid y index (inclusive).
 * @param gy1 Max grid y index (inclusive).
 * @param out_candidates Output candidate index set.
 */
void collect_candidates_from_grid(const CollisionRuntimeContext& ctx,
                                  int gx0,
                                  int gx1,
                                  int gy0,
                                  int gy1,
                                  QSet<int>& out_candidates)
{
    for (int gx = gx0; gx <= gx1; ++gx) {
        for (int gy = gy0; gy <= gy1; ++gy) {
            const auto it = ctx.spatial_cells.find(make_cell_key(gx, gy));
            if (it == ctx.spatial_cells.end()) {
                continue;
            }
            for (const int idx : it->second) {
                out_candidates.insert(idx);
            }
        }
    }
}

/**
 * @brief 基于网格索引构建候选建筑集合，包含扩圈和兜底策略。
 * @param ctx 碰撞运行时上下文。
 * @param lon 当前经度。
 * @param lat 当前纬度。
 * @param search_radius_lon_deg 查询半径（经度角度）。
 * @param search_radius_lat_deg 查询半径（纬度角度）。
 * @return 候选建筑索引集合。
 */
/**
 * @brief Build collision candidate set with neighborhood expansion fallback.
 * @param ctx Collision runtime context.
 * @param lon Current longitude.
 * @param lat Current latitude.
 * @param search_radius_lon_deg Search radius in longitude degrees.
 * @param search_radius_lat_deg Search radius in latitude degrees.
 * @return Candidate building index set.
 */
QSet<int> build_collision_candidates(const CollisionRuntimeContext& ctx,
                                     double lon,
                                     double lat,
                                     double search_radius_lon_deg,
                                     double search_radius_lat_deg)
{
    QSet<int> candidates;
    if (!is_collision_cache_ready(ctx)) {
        return candidates;
    }

    const int gx0 = static_cast<int>(std::floor((lon - search_radius_lon_deg - ctx.cache_min_lon) / ctx.cell_lon_deg));
    const int gx1 = static_cast<int>(std::floor((lon + search_radius_lon_deg - ctx.cache_min_lon) / ctx.cell_lon_deg));
    const int gy0 = static_cast<int>(std::floor((lat - search_radius_lat_deg - ctx.cache_min_lat) / ctx.cell_lat_deg));
    const int gy1 = static_cast<int>(std::floor((lat + search_radius_lat_deg - ctx.cache_min_lat) / ctx.cell_lat_deg));
    collect_candidates_from_grid(ctx, gx0, gx1, gy0, gy1, candidates);

    if (!candidates.isEmpty()) {
        return candidates;
    }

    const int center_gx = static_cast<int>(std::floor((lon - ctx.cache_min_lon) / ctx.cell_lon_deg));
    const int center_gy = static_cast<int>(std::floor((lat - ctx.cache_min_lat) / ctx.cell_lat_deg));
    const int max_ring = std::max(1, static_cast<int>(std::ceil((ctx.warning_radius_m * 2.0) / std::max(1.0, ctx.cell_size_m))));
    for (int ring = 1; ring <= max_ring && candidates.isEmpty(); ++ring) {
        collect_candidates_from_grid(ctx,
                                     center_gx - ring,
                                     center_gx + ring,
                                     center_gy - ring,
                                     center_gy + ring,
                                     candidates);
    }

    if (!candidates.isEmpty()) {
        return candidates;
    }

    for (const auto& cell_item : ctx.spatial_cells) {
        for (const int idx : cell_item.second) {
            candidates.insert(idx);
        }
    }
    return candidates;
}

DynamicsBase::DynamicsBase(Instagent* agent,
                           QObject *parent)
    : QObject(nullptr)
    , agent_(agent)
    , settings_(new DynamicsSettings(nullptr))
    , cur_wpk_(new InstagentWaypointPack(agent, nullptr))
{
}

DynamicsBase::DynamicsBase(QObject *parent)
    : QObject(nullptr)
    , settings_(new DynamicsSettings(nullptr))
    , cur_wpk_(nullptr)
{
}

DynamicsBase::~DynamicsBase()
{
    erase_collision_ctx(this);

    if(settings_)
    {
        settings_->deleteLater();
    }
    if(cur_wpk_)
    {
        cur_wpk_->deleteLater();
    }

}

void DynamicsBase::initialize(const QJsonObject &initjo)
{
    Q_UNUSED(initjo)

    CollisionRuntimeContext* ctx_ptr = ensure_collision_ctx(this);
    if (!ctx_ptr) {
        return;
    }

    QJsonObject dyn_settings = plugin_default_settings_.value("dynSettings").toObject();
    if (dyn_settings.isEmpty() && settings_) {
        dyn_settings = settings_->dynSettings;
    }

    auto& ctx = *ctx_ptr;
    ctx.enabled = dyn_settings.value("collisionCheckEnabled").toBool(false);
    ctx.check_hz = std::max(0.1, dyn_settings.value("collisionCheckHz").toDouble(10.0));
    ctx.radius_m = std::max(0.0, dyn_settings.value("collisionRadius").toDouble(3.0));
    ctx.warning_radius_m = std::max(ctx.radius_m,
                                    dyn_settings.value("collisionWarningRadius")
                                        .toDouble(std::max(30.0, ctx.radius_m * 10.0)));
    ctx.query_range_m = std::max(100.0, dyn_settings.value("collisionQueryRangeM").toDouble(1500.0));
    ctx.cell_size_m = std::max(ctx.radius_m * 2.0, dyn_settings.value("collisionIndexCellM").toDouble(80.0));
    ctx.use_fixed_test_point = dyn_settings.value("collisionUseFixedTestPoint").toBool(false);
    ctx.fixed_test_lon = dyn_settings.value("collisionFixedTestLon").toDouble(118.79576395540454);
    ctx.fixed_test_lat = dyn_settings.value("collisionFixedTestLat").toDouble(32.05614155558797);
    ctx.fixed_test_hgt = dyn_settings.value("collisionFixedTestHgt").toDouble(0.0);

    if (ctx.radius_m <= 0.0) {
        ctx.enabled = false;
    }

    ctx.next_check_sim_t = 0.0;
    ctx.next_connect_retry_sim_t = 0.0;
    ctx.cache_valid = false;
    ctx.buildings.clear();
    ctx.spatial_cells.clear();
}

void DynamicsBase::finalize()
{
    erase_collision_ctx(this);
}

bool iagnt::DynamicsBase::extract_position_correction(const QJsonArray &wpja,
                                                      double &lon_corr,
                                                      double &lat_corr,
                                                      double &hgt_corr)
{
    // 获得航路点信息
    auto lon_dyn0 = 0.0;
    auto lat_dyn0 = 0.0;
    auto hgt_dyn0 = 0.0;
    auto ref_dyn0 = 0;
    if (this->agent()->mounting_parent() != nullptr)
    {
        this->agent()->position(lon_dyn0, lat_dyn0, hgt_dyn0, ref_dyn0);
    }
    else if (dynamics_prepared())
    {
        this->position(lon_dyn0, lat_dyn0, hgt_dyn0, ref_dyn0);
    }
    else
    {
        return false;
    }

    // 提取矫正数据
    auto use_correction = false;

    if (fabs(lon_corr) > EPSILON_12 && fabs(lat_corr) > EPSILON_12 && wpja.size() > 0) {
        // 有效的经纬度位置信息，可进行位置矫正
        auto wpkjo0 = wpja.at(0).toObject();
        iagnt::InstagentWaypointEx wp0;
        wp0.from_json_object(wpkjo0);
        lon_corr = wp0.lon_ - lon_dyn0;
        lat_corr = wp0.lat_ - lat_dyn0;
        hgt_corr = wp0.hgt_ - hgt_dyn0;

        use_correction = true;
    }

    return use_correction;
}

void DynamicsBase::apply_position_correction(InstagentWaypoint &wp, const double &lon_corr, const double &lat_corr, const double &hgt_corr)
{
    wp.lon_ = wp.lon_ - lon_corr;
    wp.lat_ = wp.lat_ - lat_corr;
    wp.hgt_ = wp.hgt_ - hgt_corr;
}

void DynamicsBase::prepare(QStringList &errors)
{
    dynamics_prepared_ = true;
}

QJsonObject DynamicsBase::build_runtime_last_targeting_waypoints(const double tgtlon,
                                                                 const double tgtlat,
                                                                 const double tgthgt,
                                                                 const int tgtref){
    return QJsonObject();
}

void DynamicsBase::prestep(const double predicted_dist, quint32 nstp)
{

}

double DynamicsBase::current_total_distance()
{
    return default_current_total_dist_;
}

double DynamicsBase::summary_total_distance()
{
    return default_summary_total_dist_;
}

void DynamicsBase::update_current_total_distance(double total_distance)
{
    default_current_total_dist_ = total_distance;
}

void DynamicsBase::update_summary_total_distance(double total_distance)
{
    default_summary_total_dist_ = total_distance;
}

bool DynamicsBase::is_navigating()
{
    return false;
}

NavigationReturnType DynamicsBase::navigate(const double &dt,
                                            const double &tgtlon,
                                            const double &tgtlat,
                                            const double &tgthgt,
                                            const int &tgtref,
                                            const double &sim_timestamp)
{
    return NavigationReturnUndefined;
}

/**
 * @brief 执行建筑碰撞检测与预警检测（10Hz 节流），并在命中时上报碰撞事件。
 */
/**
 * @brief Run collision and warning checks, then emit collision event on hit.
 */
void DynamicsBase::check_and_handle_collision_event()
{
    if (!agent()) {
        return;
    }

    auto should_abort_step = [this]() {
        return agent() && agent()->should_abort_current_step();
    };

    CollisionRuntimeContext* ctx_ptr = ensure_collision_ctx(this);
    if (!ctx_ptr) {
        return;
    }
    auto& ctx = *ctx_ptr;

    if (!ctx.enabled) {
        agent()->update_collision_warning_info(false, -1.0, 0.0);
        return;
    }

    const double sim_time = agent()->runtime_t();
    const double interval = 1.0 / std::max(0.1, ctx.check_hz);
    if (sim_time + EPSILON_12 < ctx.next_check_sim_t) {
        return;
    }
    ctx.next_check_sim_t = sim_time + interval;
    agent()->update_collision_warning_info(false, -1.0, 0.0);

    if (should_abort_step()) {
        return;
    }

    if (!ctx.env_client) {
        ctx.env_client.reset(new EnvServiceClient());
    }

    if (!ctx.env_connected) {
        if (sim_time + EPSILON_12 < ctx.next_connect_retry_sim_t) {
            return;
        }
        ctx.env_connected = ctx.env_client->connectToService();
        if (!ctx.env_connected) {
            ctx.next_connect_retry_sim_t = sim_time + 2.0;
            return;
        }
    }

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    if (ctx.use_fixed_test_point) {
        lon = ctx.fixed_test_lon;
        lat = ctx.fixed_test_lat;
        hgt = ctx.fixed_test_hgt;
    } else {
        this->position(lon, lat, hgt, ref);
    }

    if (should_abort_step()) {
        return;
    }

    if (should_refresh_collision_cache(ctx, lon, lat) &&
        !rebuild_collision_cache(this, ctx, lon, lat, sim_time)) {
        return;
    }

    if (!is_collision_cache_ready(ctx) || ctx.buildings.isEmpty()) {
        return;
    }

    const double search_radius_m = std::max(ctx.radius_m, ctx.warning_radius_m);
    const double search_radius_lon_deg = meters_to_lon_degree(search_radius_m, lat);
    const double search_radius_lat_deg = meters_to_lat_degree(search_radius_m);
    const QSet<int> candidates = build_collision_candidates(ctx,
                                                            lon,
                                                            lat,
                                                            search_radius_lon_deg,
                                                            search_radius_lat_deg);

    if (candidates.isEmpty()) {
        return;
    }

    bool has_hit = false;
    QJsonArray hits;
    bool warning_found = false;
    double warning_distance_m = std::numeric_limits<double>::infinity();
    double warning_azimuth_deg = 0.0;
    QString warning_building_id;
    QPointF warning_point_lonlat;
    bool ground_elev_ready = false;
    double ground_elev = 0.0;

    for (const int idx : candidates) {
        if (should_abort_step()) {
            return;
        }
        if (idx < 0 || idx >= ctx.buildings.size()) {
            continue;
        }
        const auto& b = ctx.buildings.at(idx);

        if ((lon + search_radius_lon_deg) < b.min_lon || (lon - search_radius_lon_deg) > b.max_lon ||
            (lat + search_radius_lat_deg) < b.min_lat || (lat - search_radius_lat_deg) > b.max_lat) {
            continue;
        }

        const ClosestPointInfo closest = point_to_polygon_closest_info_m(b, lon, lat);
        if (!closest.valid) {
            continue;
        }
        const double horizontal_dist_m = closest.distance_m;
        if (horizontal_dist_m > ctx.warning_radius_m) {
            continue;
        }

        if (!ground_elev_ready) {
            const QJsonObject elev = ctx.env_client->requestSync("getElevationAt",
                                                                 QJsonObject{
                                                                     {"lat", lat},
                                                                     {"lon", lon}
                                                                 },
                                                                 600);
            ground_elev = elev.value("elev").toDouble(0.0);
            ground_elev_ready = true;
            if (should_abort_step()) {
                return;
            }
        }

        const double top_alt = ground_elev + std::max(0.0, b.height_m);
        double vertical_dist_m = 0.0;
        if (hgt > top_alt) {
            vertical_dist_m = hgt - top_alt;
        } else if (hgt < ground_elev) {
            vertical_dist_m = ground_elev - hgt;
        }

        const double dist3d = std::sqrt(horizontal_dist_m * horizontal_dist_m +
                                        vertical_dist_m * vertical_dist_m);
        if (dist3d <= ctx.warning_radius_m) {
            if (!warning_found || dist3d < warning_distance_m) {
                warning_found = true;
                warning_distance_m = dist3d;
                warning_azimuth_deg = closest.azimuth_deg;
                warning_building_id = b.id;
                warning_point_lonlat = closest.closest_lonlat;
            }
        }

        if (horizontal_dist_m > ctx.radius_m) {
            continue;
        }
        if (dist3d > ctx.radius_m) {
            continue;
        }

        has_hit = true;
        QJsonObject hit_item;
        hit_item.insert("type", "building");
        hit_item.insert("id", b.id);
        hit_item.insert("height", b.height_m);
        hit_item.insert("distanceHorizontalM", horizontal_dist_m);
        hit_item.insert("distance3dM", dist3d);
        hits.append(hit_item);
    }

    if (should_abort_step()) {
        return;
    }

    if (warning_found) {
        if (warning_distance_m <= ctx.warning_radius_m) {
            agent()->update_collision_warning_info(true, warning_distance_m, warning_azimuth_deg);
            // qInfo().noquote() << QString("[CollisionWarning] agent=%1 danger_building=%2 danger_lon=%3 danger_lat=%4 azimuth_deg=%5 distance_m=%6 warning_radius_m=%7")
            //                      .arg(agent() ? QString::number(static_cast<qulonglong>(agent()->agentId())) : QStringLiteral("unknown"))
            //                      .arg(warning_building_id.isEmpty() ? QStringLiteral("n/a") : warning_building_id)
            //                      .arg(warning_point_lonlat.x(), 0, 'f', 9)
            //                      .arg(warning_point_lonlat.y(), 0, 'f', 9)
            //                      .arg(warning_azimuth_deg, 0, 'f', 2)
            //                      .arg(warning_distance_m, 0, 'f', 3)
            //                      .arg(ctx.warning_radius_m, 0, 'f', 3);
        }
        // qInfo().noquote() << QString("[CollisionRisk] agent=%1 danger_building=%2 danger_lon=%3 danger_lat=%4 azimuth_deg=%5 distance_m=%6 collision_radius_m=%7 warning_radius_m=%8")
        //                      .arg(agent() ? QString::number(static_cast<qulonglong>(agent()->agentId())) : QStringLiteral("unknown"))
        //                      .arg(warning_building_id.isEmpty() ? QStringLiteral("n/a") : warning_building_id)
        //                      .arg(warning_point_lonlat.x(), 0, 'f', 9)
        //                      .arg(warning_point_lonlat.y(), 0, 'f', 9)
        //                      .arg(warning_azimuth_deg, 0, 'f', 2)
        //                      .arg(warning_distance_m, 0, 'f', 3)
        //                      .arg(ctx.radius_m, 0, 'f', 3)
        //                      .arg(ctx.warning_radius_m, 0, 'f', 3);
    }

    if (!has_hit) {
        return;
    }

    QJsonObject event;
    event.insert("hit", true);
    event.insert("source", "dynamics.localBuildingIndex");
    event.insert("simTime", sim_time);
    event.insert("radiusM", ctx.radius_m);
    event.insert("hits", hits);
    event.insert("position", QJsonObject{
                                  {"lon", lon},
                                  {"lat", lat},
                                  {"hgt", hgt},
                                  {"ref", ref}
                              });

    if (agent()) {
        event.insert("agentId", QString::number(static_cast<qulonglong>(agent()->agentId())));
    }

    this->handle_collision_event(event);
}

bool DynamicsBase::prepare_mode(int mode, QJsonObject pjo)
{
    return false;
}

QList<int> DynamicsBase::get_modes() const
{
    return QList<int>();
}

int DynamicsBase::get_mode_default() const
{
    return -1;
}

bool DynamicsBase::shift_mode(int mode)
{
    return false;
}

QList<int> DynamicsBase::get_mode_details(QJsonArray &mode_details) const
{
    QList<int> r;
    return r;
}

bool DynamicsBase::check_mode(int mode, QJsonObject pjo)
{
    return true;
}

int DynamicsBase::get_current_mode()
{
    return get_mode_default();
}

bool DynamicsBase::prepare_and_shift_mode(int mode, QJsonObject pjo)
{
    if (agent() && !runtimecontrol::mayMutate(QString::number(agent()->instagent_id()))) return false;
    auto good_prepare = prepare_mode(mode, pjo);
    if (!good_prepare) {
        return false;
    }
    return shift_mode(mode);
}

AgentDynamicsWorkingStatus DynamicsBase::working_status()
{
    return AgentDynamicsWorkingRunning;
}

void DynamicsBase::sync_to_agent()
{

}

void DynamicsBase::load_handover_position_and_attitude()
{
    auto& hopos = this->handover_position_;
    this->position(hopos.handover_lon_,
                   hopos.handover_lat_,
                   hopos.handover_hgt_,
                   hopos.handover_ref_);

    auto& hoatt = this->handover_attitude_;
    this->attitude(hoatt.handover_roll_,
                   hoatt.handover_pitch_,
                   hoatt.handover_azimuth_);

}

Instagent *DynamicsBase::agent() const
{
    return agent_;
}

void DynamicsBase::bind_agent(Instagent *new_agent)
{
    if (!new_agent) {
        return;
    }
    agent_ = new_agent;
    if (!this->cur_wpk_) {
        this->cur_wpk_ = new InstagentWaypointPack(new_agent, nullptr);
    }
}

DynamicsSettings *DynamicsBase::settings() const
{
    return settings_;
}

void DynamicsBase::load_config_from_json(const QString &plugin_name)
{
    auto plugin_json_file_path = iagnt::InstagentCommon::get_dynamics_plugin_json_path(plugin_name);
    auto json = iagnt::InstagentCommon::read_json_file_object(plugin_json_file_path);

    this->plugin_name_ = plugin_name;
    this->plugin_note_ = json["pluginNote"].toString();
    this->plugin_note_i18n_ = json["pluginNoteI18n"].toString();
    this->plugin_signature_ = json["pluginSignature"].toString();
    this->plugin_default_settings_ = json["pluginDefaultSettings"].toObject();

}

QString DynamicsBase::plugin_name() const
{
    return this->plugin_name_;
}

bool DynamicsBase::dynamics_prepared() const
{
    return dynamics_prepared_;
}

QJsonObject DynamicsBase::plugin_default_settings() const
{
    return plugin_default_settings_;
}

void DynamicsBase::set_plugin_default_settings(const QJsonObject &new_plugin_default_settings)
{
    plugin_default_settings_ = new_plugin_default_settings;
}

iagnt::InstagentWaypointPack *DynamicsBase::current_wpk() const
{
    return cur_wpk_;
}

QString DynamicsBase::plugin_signature() const
{
    return plugin_signature_;
}

QString DynamicsBase::plugin_note_i18n() const
{
    return plugin_note_i18n_;
}

QString DynamicsBase::plugin_note() const
{
    return plugin_note_;
}

DynamicsHandOverAttitude DynamicsBase::handover_attitude() const
{
    return handover_attitude_;
}

void DynamicsBase::set_handover_attitude(const DynamicsHandOverAttitude &newHandover_attitude)
{
    handover_attitude_ = newHandover_attitude;
}

DynamicsHandOverPosition DynamicsBase::handover_position() const
{
    return handover_position_;
}

void DynamicsBase::set_handover_position(const DynamicsHandOverPosition &newHandover_position)
{
    handover_position_ = newHandover_position;
}



}
