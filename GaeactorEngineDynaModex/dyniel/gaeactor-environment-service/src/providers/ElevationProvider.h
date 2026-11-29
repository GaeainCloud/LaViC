#pragma once
#include "IElevationProvider.h"
#include <QHash>
#include <QMutex>
#include <QSet>
#include <QString>
#include <QVector>
#include <optional>

struct HgtTileId {
    int south_lat = 0;
    int west_lon = 0;
};

struct HgtTileMeta {
    HgtTileId id;
    QString path;
    double south_lat = 0.0;
    double west_lon = 0.0;
    double north_lat = 0.0;
    double east_lon = 0.0;
    int samples = 0;
    qint64 size_bytes = 0;
};

struct HgtGridCoord {
    double row = 0.0;
    double col = 0.0;
};

enum class TileStatus {
    NotLoaded,
    Ready,
    Missing,
    InvalidSize,
    ReadError
};

struct ElevationSample {
    bool ok = false;
    bool stale = false;
    double elev_m = 0.0;
    QString source_tile;
    QString error;
};

class HgtTileCatalog {
public:
    bool scanDirectory(const QString& hgt_dir);
    bool addFile(const QString& path, HgtTileMeta& meta, QString& error);
    bool removeTile(const HgtTileId& id, HgtTileMeta* removed = nullptr);
    bool removePath(const QString& path, HgtTileMeta* removed = nullptr);
    std::optional<HgtTileMeta> findTile(double lat, double lon) const;
    std::optional<HgtTileMeta> findTile(const HgtTileId& id) const;
    QVector<HgtTileMeta> tilesForBbox(double south, double west, double north, double east) const;
    QVector<HgtTileMeta> metas() const;
    int tileCount() const;

    static bool parseTileFileName(const QString& fileName, HgtTileId& id);
    static int samplesForFileSize(qint64 sizeBytes);
    static QString tileKey(const HgtTileId& id);

private:
    QHash<QString, HgtTileMeta> m_tiles;
};

class HgtTile {
public:
    HgtTileMeta meta;
    QVector<qint16> heights;
    TileStatus status = TileStatus::NotLoaded;
    quint64 last_used_tick = 0;

    bool load(const HgtTileMeta& tileMeta);
    ElevationSample sample(double lat, double lon) const;
    qint16 valueAt(int row, int col) const;

    static HgtGridCoord gridPosition(const HgtTileMeta& tileMeta, double lat, double lon);
    static bool isVoidValue(qint16 value);
};

class HgtTileStore {
public:
    bool scanDirectory(const QString& hgt_dir);
    bool importFile(const QString& path, HgtTileMeta& meta, TileStatus& status, QString& error);
    bool removeTile(const HgtTileId& id, HgtTileMeta* removed = nullptr);
    bool removePath(const QString& path, HgtTileMeta* removed = nullptr);
    bool preload(const QVector<HgtTileMeta>& metas, bool retainOnlyTheseTiles = false);
    const HgtTile* tileFor(double lat, double lon);
    ElevationSample sample(double lat, double lon);
    QVector<HgtTileMeta> tilesForBbox(double south, double west, double north, double east) const;
    void setMaxLoadedTiles(int maxLoadedTiles);
    int maxLoadedTiles() const;
    int activeTileCount() const;

    int loadedTileCount() const;
    int catalogTileCount() const;
    TileStatus statusFor(const HgtTileId& id) const;
    QString hgtDir() const;
    QVector<HgtTileMeta> catalogMetas() const;

private:
    static bool sameFileMeta(const HgtTileMeta& lhs, const HgtTileMeta& rhs);
    HgtTile* loadTile(const HgtTileMeta& meta);
    void trimLoadedTiles();

    QString m_hgt_dir;
    HgtTileCatalog m_catalog;
    QHash<QString, HgtTile> m_tiles;
    QSet<QString> m_active_tile_keys;
    int m_max_loaded_tiles = 8;
    quint64 m_tile_access_tick = 0;
};

struct H3CachedElevation {
    quint64 h3 = 0;
    int resolution = 10;
    ElevationSample sample;
    quint64 updated_tick = 0;
    quint64 last_used_tick = 0;
};

struct ElevationBatchStats {
    int input_count = 0;
    int unique_h3_count = 0;
    int cache_hit = 0;
    int cache_miss = 0;
    double latency_ms = 0.0;
};

// HGT + H3 高程 provider。HGT 是原始数据源，H3 只做批量去重和缓存键。
class ElevationProvider : public IElevationProvider {
public:
    ElevationProvider();

    QJsonObject query(double lat, double lon) override;
    QJsonObject queryBatch(const QJsonArray& points,
                           int resolution = 10,
                           quint64 tick = 0,
                           bool allowStale = true) override;
    QJsonObject prepareArea(const QJsonObject& params) override;
    QJsonObject importHgtData(const QJsonObject& params) override;
    QJsonObject removeHgtData(const QJsonObject& params) override;
    QJsonObject queryHgtData(const QJsonObject& params) const override;
    QJsonObject diagnostics() const override;

    bool configureHgtDirectory(const QString& hgtDir);

    int queryResolution() const;
    int cacheSize() const;

private:
    struct QueryResult {
        ElevationSample sample;
        quint64 h3 = 0;
        bool h3_ok = false;
    };

    void ensureInitializedLocked();
    QueryResult queryPointLocked(double lat,
                                 double lon,
                                 int resolution,
                                 quint64 tick,
                                 ElevationBatchStats& stats);
    bool computeH3(double lat, double lon, int resolution, quint64& h3) const;
    void insertCacheLocked(quint64 h3, int resolution, const ElevationSample& sample, quint64 tick);
    void trimCacheLocked();
    void refreshHgtCatalogLocked(bool force);
    QJsonObject sampleToJson(const QString& id, const QueryResult& result) const;
    QJsonObject statsToJson(const ElevationBatchStats& stats) const;
    QJsonObject tileMetaToJson(const HgtTileMeta& meta, TileStatus status) const;
    QJsonObject prepareAreaLocked(const QJsonObject& params);
    QJsonObject diagnosticsLocked() const;
    QString resolveHgtDirectory() const;

    mutable QMutex m_mutex;
    bool m_initialized = false;
    bool m_enabled = false;
    QString m_hgt_dir;
    HgtTileStore m_store;
    int m_query_res = 10;
    int m_cache_max_cells = 1000;
    int m_rescan_interval_ms = 5000;
    qint64 m_last_catalog_scan_ms = 0;
    quint64 m_query_tick = 0;
    QHash<quint64, H3CachedElevation> m_cache;
    quint64 m_total_cache_hit = 0;
    quint64 m_total_cache_miss = 0;
    quint64 m_no_tile_count = 0;
    quint64 m_void_sample_count = 0;
    double m_last_batch_latency_ms = 0.0;
};
