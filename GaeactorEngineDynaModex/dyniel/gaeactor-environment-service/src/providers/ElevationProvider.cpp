#include "ElevationProvider.h"
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonObject>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QStringList>
#include <QtGlobal>
#include <algorithm>
#include <cmath>
#include <limits>

#include <h3api.h>

namespace {

constexpr qint16 kHgtVoidValue = -32768;
constexpr int kDefaultH3Resolution = 10;
constexpr int kMinH3Resolution = 0;
constexpr int kMaxH3Resolution = 15;
constexpr int kDefaultCacheMaxCells = 1000;
constexpr int kDefaultMaxLoadedTiles = 8;
constexpr int kDefaultRescanIntervalMs = 5000;
constexpr double kDefaultPrepareMarginDeg = 0.01;
constexpr double kCoordEpsilon = 1e-12;
constexpr const char* kFixedHgtDirectory = "/home/lavic/core/serviceData/hgt";

#ifndef M_PI
constexpr double M_PI = 3.14159265358979323846;
#endif

double degToRad(double degrees)
{
    return degrees * M_PI / 180.0;
}

bool isFiniteCoord(double value)
{
    return std::isfinite(value);
}

double jsonDoubleOrNaN(const QJsonObject& object, const QString& key)
{
    return object.value(key).toDouble(std::numeric_limits<double>::quiet_NaN());
}

bool isValidBbox(double south, double west, double north, double east)
{
    return isFiniteCoord(south) && isFiniteCoord(west)
        && isFiniteCoord(north) && isFiniteCoord(east)
        && south <= north && west <= east
        && south >= -90.0 && north <= 90.0
        && west >= -180.0 && east <= 180.0;
}

QString hgtCatalogSignature(QVector<HgtTileMeta> metas)
{
    std::sort(metas.begin(), metas.end(), [](const HgtTileMeta& lhs, const HgtTileMeta& rhs) {
        if (lhs.id.south_lat != rhs.id.south_lat) {
            return lhs.id.south_lat < rhs.id.south_lat;
        }
        return lhs.id.west_lon < rhs.id.west_lon;
    });

    QStringList parts;
    parts.reserve(metas.size());
    for (const HgtTileMeta& meta : metas) {
        parts.append(QStringLiteral("%1:%2:%3:%4:%5")
                         .arg(meta.id.south_lat)
                         .arg(meta.id.west_lon)
                         .arg(QFileInfo(meta.path).absoluteFilePath())
                         .arg(meta.size_bytes)
                         .arg(meta.samples));
    }
    return parts.join(QStringLiteral("|"));
}

qint16 readBigEndianInt16(const char* bytes)
{
    const quint16 hi = static_cast<quint8>(bytes[0]);
    const quint16 lo = static_cast<quint8>(bytes[1]);
    return static_cast<qint16>((hi << 8) | lo);
}

QJsonObject makeErrorSampleJson(const QString& id,
                                const QString& error,
                                quint64 h3 = 0,
                                bool h3Ok = false)
{
    QJsonObject object{
        { "ok", false },
        { "elev", 0.0 },
        { "elev_m", 0.0 },
        { "stale", false },
        { "error", error }
    };
    if (!id.isEmpty()) {
        object.insert(QStringLiteral("id"), id);
    }
    if (h3Ok) {
        object.insert(QStringLiteral("h3"), QString::number(h3, 16));
    }
    return object;
}

QString sampleErrorForStatus(TileStatus status)
{
    switch (status) {
    case TileStatus::Missing:
        return QStringLiteral("no_tile");
    case TileStatus::InvalidSize:
        return QStringLiteral("invalid_tile");
    case TileStatus::ReadError:
        return QStringLiteral("read_error");
    case TileStatus::NotLoaded:
        return QStringLiteral("not_loaded");
    case TileStatus::Ready:
        break;
    }
    return QStringLiteral("unknown_tile_error");
}

QString tileStatusToString(TileStatus status)
{
    switch (status) {
    case TileStatus::NotLoaded:
        return QStringLiteral("not_loaded");
    case TileStatus::Ready:
        return QStringLiteral("ready");
    case TileStatus::Missing:
        return QStringLiteral("missing");
    case TileStatus::InvalidSize:
        return QStringLiteral("invalid_size");
    case TileStatus::ReadError:
        return QStringLiteral("read_error");
    }
    return QStringLiteral("unknown");
}

QString formatTileFileName(const HgtTileId& id)
{
    const QChar latHemisphere = id.south_lat < 0 ? QChar('S') : QChar('N');
    const QChar lonHemisphere = id.west_lon < 0 ? QChar('W') : QChar('E');
    return QStringLiteral("%1%2%3%4.hgt")
        .arg(latHemisphere)
        .arg(std::abs(id.south_lat), 2, 10, QLatin1Char('0'))
        .arg(lonHemisphere)
        .arg(std::abs(id.west_lon), 3, 10, QLatin1Char('0'));
}

bool tileIdFromParams(const QJsonObject& params, HgtTileId& id, QString& error)
{
    if (params.contains(QStringLiteral("tile"))) {
        QString tile = params.value(QStringLiteral("tile")).toString().trimmed();
        if (!tile.endsWith(QStringLiteral(".hgt"), Qt::CaseInsensitive)) {
            tile += QStringLiteral(".hgt");
        }
        if (!HgtTileCatalog::parseTileFileName(tile, id)) {
            error = QStringLiteral("invalid_tile");
            return false;
        }
        return true;
    }

    if (params.contains(QStringLiteral("south_lat")) && params.contains(QStringLiteral("west_lon"))) {
        id.south_lat = params.value(QStringLiteral("south_lat")).toInt();
        id.west_lon = params.value(QStringLiteral("west_lon")).toInt();
        if (id.south_lat < -90 || id.south_lat > 89 || id.west_lon < -180 || id.west_lon > 179) {
            error = QStringLiteral("invalid_tile");
            return false;
        }
        return true;
    }

    error = QStringLiteral("missing_tile_selector");
    return false;
}

} // namespace

QString HgtTileCatalog::tileKey(const HgtTileId& id)
{
    return QStringLiteral("%1:%2").arg(id.south_lat).arg(id.west_lon);
}

bool HgtTileCatalog::parseTileFileName(const QString& fileName, HgtTileId& id)
{
    static const QRegularExpression pattern(
        QStringLiteral("^([NS])(\\d{2})([EW])(\\d{3})\\.hgt$"),
        QRegularExpression::CaseInsensitiveOption);

    const QRegularExpressionMatch match = pattern.match(QFileInfo(fileName).fileName());
    if (!match.hasMatch()) {
        return false;
    }

    const QString latHemisphere = match.captured(1).toUpper();
    const int latAbs = match.captured(2).toInt();
    const QString lonHemisphere = match.captured(3).toUpper();
    const int lonAbs = match.captured(4).toInt();

    const int southLat = (latHemisphere == QStringLiteral("S")) ? -latAbs : latAbs;
    const int westLon = (lonHemisphere == QStringLiteral("W")) ? -lonAbs : lonAbs;

    if (southLat < -90 || southLat > 89 || westLon < -180 || westLon > 179) {
        return false;
    }

    id.south_lat = southLat;
    id.west_lon = westLon;
    return true;
}

int HgtTileCatalog::samplesForFileSize(qint64 sizeBytes)
{
    static constexpr qint64 kSrtm3Size = 1201LL * 1201LL * 2LL;
    static constexpr qint64 kSrtm1Size = 3601LL * 3601LL * 2LL;

    if (sizeBytes == kSrtm3Size) {
        return 1201;
    }
    if (sizeBytes == kSrtm1Size) {
        return 3601;
    }
    return 0;
}

bool HgtTileCatalog::scanDirectory(const QString& hgt_dir)
{
    m_tiles.clear();
    QDir dir(hgt_dir);
    if (!dir.exists()) {
        return false;
    }

    const QFileInfoList files = dir.entryInfoList(
        QStringList{ QStringLiteral("*.hgt"), QStringLiteral("*.HGT") },
        QDir::Files | QDir::Readable,
        QDir::Name);

    for (const QFileInfo& fileInfo : files) {
        HgtTileId id;
        if (!parseTileFileName(fileInfo.fileName(), id)) {
            continue;
        }

        HgtTileMeta meta;
        meta.id = id;
        meta.path = fileInfo.absoluteFilePath();
        meta.south_lat = static_cast<double>(id.south_lat);
        meta.west_lon = static_cast<double>(id.west_lon);
        meta.north_lat = meta.south_lat + 1.0;
        meta.east_lon = meta.west_lon + 1.0;
        meta.size_bytes = fileInfo.size();
        meta.samples = samplesForFileSize(meta.size_bytes);
        m_tiles.insert(tileKey(id), meta);
    }

    return true;
}

bool HgtTileCatalog::addFile(const QString& path, HgtTileMeta& meta, QString& error)
{
    const QFileInfo fileInfo(path);
    if (path.trimmed().isEmpty()) {
        error = QStringLiteral("empty_path");
        return false;
    }
    if (!fileInfo.exists()) {
        error = QStringLiteral("not_found");
        return false;
    }
    if (!fileInfo.isFile()) {
        error = QStringLiteral("not_file");
        return false;
    }
    if (!fileInfo.isReadable()) {
        error = QStringLiteral("not_readable");
        return false;
    }

    HgtTileId id;
    if (!parseTileFileName(fileInfo.fileName(), id)) {
        error = QStringLiteral("invalid_name");
        return false;
    }

    const int samples = samplesForFileSize(fileInfo.size());
    if (samples == 0) {
        error = QStringLiteral("invalid_size");
        return false;
    }

    meta = HgtTileMeta();
    meta.id = id;
    meta.path = fileInfo.absoluteFilePath();
    meta.south_lat = static_cast<double>(id.south_lat);
    meta.west_lon = static_cast<double>(id.west_lon);
    meta.north_lat = meta.south_lat + 1.0;
    meta.east_lon = meta.west_lon + 1.0;
    meta.size_bytes = fileInfo.size();
    meta.samples = samples;
    m_tiles.insert(tileKey(id), meta);
    return true;
}

bool HgtTileCatalog::removeTile(const HgtTileId& id, HgtTileMeta* removed)
{
    const QString key = tileKey(id);
    auto it = m_tiles.find(key);
    if (it == m_tiles.end()) {
        return false;
    }
    if (removed) {
        *removed = it.value();
    }
    m_tiles.erase(it);
    return true;
}

bool HgtTileCatalog::removePath(const QString& path, HgtTileMeta* removed)
{
    const QString absolutePath = QFileInfo(path).absoluteFilePath();
    for (auto it = m_tiles.begin(); it != m_tiles.end(); ++it) {
        if (QFileInfo(it.value().path).absoluteFilePath() == absolutePath) {
            if (removed) {
                *removed = it.value();
            }
            m_tiles.erase(it);
            return true;
        }
    }
    return false;
}

std::optional<HgtTileMeta> HgtTileCatalog::findTile(double lat, double lon) const
{
    if (!isFiniteCoord(lat) || !isFiniteCoord(lon)) {
        return std::nullopt;
    }

    for (auto it = m_tiles.constBegin(); it != m_tiles.constEnd(); ++it) {
        const HgtTileMeta& meta = it.value();
        if (lat + kCoordEpsilon >= meta.south_lat
            && lat - kCoordEpsilon <= meta.north_lat
            && lon + kCoordEpsilon >= meta.west_lon
            && lon - kCoordEpsilon <= meta.east_lon) {
            return meta;
        }
    }

    return std::nullopt;
}

std::optional<HgtTileMeta> HgtTileCatalog::findTile(const HgtTileId& id) const
{
    const QString key = tileKey(id);
    auto it = m_tiles.constFind(key);
    if (it == m_tiles.constEnd()) {
        return std::nullopt;
    }
    return it.value();
}

QVector<HgtTileMeta> HgtTileCatalog::tilesForBbox(double south, double west, double north, double east) const
{
    QVector<HgtTileMeta> result;
    for (auto it = m_tiles.constBegin(); it != m_tiles.constEnd(); ++it) {
        const HgtTileMeta& meta = it.value();
        const bool intersects = !(meta.east_lon < west
                                  || meta.west_lon > east
                                  || meta.north_lat < south
                                  || meta.south_lat > north);
        if (intersects) {
            result.push_back(meta);
        }
    }
    return result;
}

QVector<HgtTileMeta> HgtTileCatalog::metas() const
{
    QVector<HgtTileMeta> result;
    result.reserve(m_tiles.size());
    for (auto it = m_tiles.constBegin(); it != m_tiles.constEnd(); ++it) {
        result.push_back(it.value());
    }
    return result;
}

int HgtTileCatalog::tileCount() const
{
    return m_tiles.size();
}

bool HgtTile::isVoidValue(qint16 value)
{
    return value == kHgtVoidValue;
}

bool HgtTile::load(const HgtTileMeta& tileMeta)
{
    meta = tileMeta;
    heights.clear();

    if (meta.samples != 1201 && meta.samples != 3601) {
        status = TileStatus::InvalidSize;
        return false;
    }

    QFile file(meta.path);
    if (!file.exists()) {
        status = TileStatus::Missing;
        return false;
    }
    if (!file.open(QIODevice::ReadOnly)) {
        status = TileStatus::ReadError;
        return false;
    }

    const QByteArray bytes = file.readAll();
    const qint64 expectedSize = static_cast<qint64>(meta.samples) * meta.samples * 2LL;
    if (bytes.size() != expectedSize) {
        status = TileStatus::InvalidSize;
        heights.clear();
        return false;
    }

    const int sampleCount = meta.samples * meta.samples;
    heights.resize(sampleCount);
    const char* data = bytes.constData();
    for (int i = 0; i < sampleCount; ++i) {
        heights[i] = readBigEndianInt16(data + (i * 2));
    }

    status = TileStatus::Ready;
    return true;
}

HgtGridCoord HgtTile::gridPosition(const HgtTileMeta& tileMeta, double lat, double lon)
{
    HgtGridCoord coord;
    if (tileMeta.samples <= 1) {
        return coord;
    }

    const double stepDeg = 1.0 / static_cast<double>(tileMeta.samples - 1);
    coord.row = (tileMeta.north_lat - lat) / stepDeg;
    coord.col = (lon - tileMeta.west_lon) / stepDeg;
    return coord;
}

qint16 HgtTile::valueAt(int row, int col) const
{
    if (status != TileStatus::Ready || row < 0 || col < 0 || row >= meta.samples || col >= meta.samples) {
        return kHgtVoidValue;
    }
    return heights.at(row * meta.samples + col);
}

ElevationSample HgtTile::sample(double lat, double lon) const
{
    ElevationSample sample;
    sample.source_tile = QFileInfo(meta.path).fileName();

    if (status != TileStatus::Ready) {
        sample.error = sampleErrorForStatus(status);
        return sample;
    }
    if (!isFiniteCoord(lat) || !isFiniteCoord(lon)
        || lat + kCoordEpsilon < meta.south_lat
        || lat - kCoordEpsilon > meta.north_lat
        || lon + kCoordEpsilon < meta.west_lon
        || lon - kCoordEpsilon > meta.east_lon) {
        sample.error = QStringLiteral("out_of_range");
        return sample;
    }

    HgtGridCoord coord = gridPosition(meta, lat, lon);
    coord.row = std::clamp(coord.row, 0.0, static_cast<double>(meta.samples - 1));
    coord.col = std::clamp(coord.col, 0.0, static_cast<double>(meta.samples - 1));

    const int row0 = static_cast<int>(std::floor(coord.row));
    const int col0 = static_cast<int>(std::floor(coord.col));
    const int row1 = std::min(row0 + 1, meta.samples - 1);
    const int col1 = std::min(col0 + 1, meta.samples - 1);
    const double rowWeight = coord.row - row0;
    const double colWeight = coord.col - col0;

    const qint16 h00 = valueAt(row0, col0);
    const qint16 h01 = valueAt(row0, col1);
    const qint16 h10 = valueAt(row1, col0);
    const qint16 h11 = valueAt(row1, col1);

    if (isVoidValue(h00) || isVoidValue(h01) || isVoidValue(h10) || isVoidValue(h11)) {
        sample.error = QStringLiteral("void_sample");
        return sample;
    }

    const double top = static_cast<double>(h00) * (1.0 - colWeight)
        + static_cast<double>(h01) * colWeight;
    const double bottom = static_cast<double>(h10) * (1.0 - colWeight)
        + static_cast<double>(h11) * colWeight;

    sample.ok = true;
    sample.elev_m = top * (1.0 - rowWeight) + bottom * rowWeight;
    return sample;
}

bool HgtTileStore::scanDirectory(const QString& hgt_dir)
{
    HgtTileCatalog nextCatalog;
    m_hgt_dir = hgt_dir;
    if (!nextCatalog.scanDirectory(hgt_dir)) {
        m_catalog = HgtTileCatalog();
        m_tiles.clear();
        m_active_tile_keys.clear();
        return false;
    }

    QHash<QString, HgtTile> retainedTiles;
    const QVector<HgtTileMeta> nextMetas = nextCatalog.metas();
    for (const HgtTileMeta& meta : nextMetas) {
        const QString key = HgtTileCatalog::tileKey(meta.id);
        auto it = m_tiles.find(key);
        if (it == m_tiles.end() || !sameFileMeta(it.value().meta, meta)) {
            continue;
        }
        HgtTile tile = it.value();
        tile.meta = meta;
        retainedTiles.insert(key, tile);
    }

    QSet<QString> retainedActiveKeys;
    for (const QString& key : m_active_tile_keys) {
        const auto found = std::find_if(nextMetas.constBegin(), nextMetas.constEnd(),
                                        [&key](const HgtTileMeta& meta) {
                                            return HgtTileCatalog::tileKey(meta.id) == key;
                                        });
        if (found != nextMetas.constEnd()) {
            retainedActiveKeys.insert(key);
        }
    }

    m_catalog = nextCatalog;
    m_tiles = retainedTiles;
    m_active_tile_keys = retainedActiveKeys;
    trimLoadedTiles();
    return true;
}

bool HgtTileStore::importFile(const QString& path, HgtTileMeta& meta, TileStatus& status, QString& error)
{
    status = TileStatus::NotLoaded;
    if (!m_catalog.addFile(path, meta, error)) {
        if (error == QStringLiteral("invalid_size")) {
            status = TileStatus::InvalidSize;
        } else if (error == QStringLiteral("not_found")) {
            status = TileStatus::Missing;
        }
        return false;
    }

    HgtTile tile;
    const bool loaded = tile.load(meta);
    status = tile.status;
    if (!loaded || tile.status != TileStatus::Ready) {
        m_catalog.removeTile(meta.id);
        error = sampleErrorForStatus(tile.status);
        return false;
    }

    m_tiles.insert(HgtTileCatalog::tileKey(meta.id), tile);
    trimLoadedTiles();
    if (m_hgt_dir.trimmed().isEmpty()) {
        m_hgt_dir = QFileInfo(meta.path).absolutePath();
    }
    return true;
}

bool HgtTileStore::removeTile(const HgtTileId& id, HgtTileMeta* removed)
{
    HgtTileMeta removedMeta;
    if (!m_catalog.removeTile(id, &removedMeta)) {
        return false;
    }
    m_tiles.remove(HgtTileCatalog::tileKey(id));
    m_active_tile_keys.remove(HgtTileCatalog::tileKey(id));
    if (removed) {
        *removed = removedMeta;
    }
    return true;
}

bool HgtTileStore::removePath(const QString& path, HgtTileMeta* removed)
{
    HgtTileMeta removedMeta;
    if (!m_catalog.removePath(path, &removedMeta)) {
        return false;
    }
    m_tiles.remove(HgtTileCatalog::tileKey(removedMeta.id));
    m_active_tile_keys.remove(HgtTileCatalog::tileKey(removedMeta.id));
    if (removed) {
        *removed = removedMeta;
    }
    return true;
}

bool HgtTileStore::preload(const QVector<HgtTileMeta>& metas, bool retainOnlyTheseTiles)
{
    QSet<QString> requestedKeys;
    requestedKeys.reserve(metas.size());
    for (const HgtTileMeta& meta : metas) {
        requestedKeys.insert(HgtTileCatalog::tileKey(meta.id));
    }
    if (retainOnlyTheseTiles) {
        m_active_tile_keys = requestedKeys;
        for (auto it = m_tiles.begin(); it != m_tiles.end();) {
            if (!m_active_tile_keys.contains(it.key())) {
                it = m_tiles.erase(it);
            } else {
                ++it;
            }
        }
    }

    bool allReady = true;
    for (const HgtTileMeta& meta : metas) {
        HgtTile* tile = loadTile(meta);
        allReady = allReady && tile && tile->status == TileStatus::Ready;
    }
    trimLoadedTiles();
    return allReady;
}

HgtTile* HgtTileStore::loadTile(const HgtTileMeta& meta)
{
    const QString key = HgtTileCatalog::tileKey(meta.id);
    auto it = m_tiles.find(key);
    if (it == m_tiles.end()) {
        HgtTile tile;
        tile.load(meta);
        it = m_tiles.insert(key, tile);
    }
    it.value().last_used_tick = ++m_tile_access_tick;
    trimLoadedTiles();
    return &it.value();
}

const HgtTile* HgtTileStore::tileFor(double lat, double lon)
{
    const std::optional<HgtTileMeta> meta = m_catalog.findTile(lat, lon);
    if (!meta.has_value()) {
        return nullptr;
    }
    return loadTile(meta.value());
}

ElevationSample HgtTileStore::sample(double lat, double lon)
{
    const HgtTile* tile = tileFor(lat, lon);
    if (!tile) {
        ElevationSample sample;
        sample.error = QStringLiteral("no_tile");
        return sample;
    }
    return tile->sample(lat, lon);
}

QVector<HgtTileMeta> HgtTileStore::tilesForBbox(double south, double west, double north, double east) const
{
    return m_catalog.tilesForBbox(south, west, north, east);
}

void HgtTileStore::setMaxLoadedTiles(int maxLoadedTiles)
{
    m_max_loaded_tiles = std::max(1, maxLoadedTiles);
    trimLoadedTiles();
}

int HgtTileStore::maxLoadedTiles() const
{
    return m_max_loaded_tiles;
}

int HgtTileStore::activeTileCount() const
{
    return m_active_tile_keys.size();
}

void HgtTileStore::trimLoadedTiles()
{
    const int effectiveMax = std::max(m_max_loaded_tiles, m_active_tile_keys.size() + 1);
    while (m_tiles.size() > effectiveMax) {
        auto oldest = m_tiles.end();
        for (auto it = m_tiles.begin(); it != m_tiles.end(); ++it) {
            if (m_active_tile_keys.contains(it.key())) {
                continue;
            }
            if (oldest == m_tiles.end()
                || it.value().last_used_tick < oldest.value().last_used_tick) {
                oldest = it;
            }
        }
        if (oldest == m_tiles.end()) {
            return;
        }
        m_tiles.erase(oldest);
    }
}

int HgtTileStore::loadedTileCount() const
{
    int count = 0;
    for (auto it = m_tiles.constBegin(); it != m_tiles.constEnd(); ++it) {
        if (it.value().status == TileStatus::Ready) {
            ++count;
        }
    }
    return count;
}

int HgtTileStore::catalogTileCount() const
{
    return m_catalog.tileCount();
}

TileStatus HgtTileStore::statusFor(const HgtTileId& id) const
{
    const QString key = HgtTileCatalog::tileKey(id);
    auto it = m_tiles.constFind(key);
    if (it != m_tiles.constEnd()) {
        return it.value().status;
    }
    return m_catalog.findTile(id).has_value() ? TileStatus::NotLoaded : TileStatus::Missing;
}

QString HgtTileStore::hgtDir() const
{
    return m_hgt_dir;
}

QVector<HgtTileMeta> HgtTileStore::catalogMetas() const
{
    return m_catalog.metas();
}

bool HgtTileStore::sameFileMeta(const HgtTileMeta& lhs, const HgtTileMeta& rhs)
{
    return QFileInfo(lhs.path).absoluteFilePath() == QFileInfo(rhs.path).absoluteFilePath()
        && lhs.size_bytes == rhs.size_bytes
        && lhs.samples == rhs.samples;
}

ElevationProvider::ElevationProvider()
{
    m_query_res = kDefaultH3Resolution;
    m_cache_max_cells = kDefaultCacheMaxCells;
    m_store.setMaxLoadedTiles(kDefaultMaxLoadedTiles);
}

QString ElevationProvider::resolveHgtDirectory() const
{
    return QString::fromLatin1(kFixedHgtDirectory);
}

bool ElevationProvider::configureHgtDirectory(const QString& hgtDir)
{
    QMutexLocker locker(&m_mutex);
    m_initialized = false;
    m_enabled = false;
    m_hgt_dir = hgtDir.trimmed();
    m_store = HgtTileStore();
    m_cache.clear();
    ensureInitializedLocked();
    return m_enabled;
}

void ElevationProvider::ensureInitializedLocked()
{
    if (m_initialized) {
        refreshHgtCatalogLocked(false);
        return;
    }

    bool ok = false;
    const int configuredResolution = QString::fromLocal8Bit(qgetenv("GAEA_ELEVATION_QUERY_RES"))
        .trimmed()
        .toInt(&ok);
    if (ok) {
        m_query_res = std::clamp(configuredResolution, kMinH3Resolution, kMaxH3Resolution);
    }

    ok = false;
    const int configuredCacheMax = QString::fromLocal8Bit(qgetenv("GAEA_ELEVATION_CACHE_MAX_CELLS"))
        .trimmed()
        .toInt(&ok);
    if (ok) {
        m_cache_max_cells = std::max(1, configuredCacheMax);
    }

    ok = false;
    const int configuredMaxLoadedTiles = QString::fromLocal8Bit(qgetenv("GAEA_ELEVATION_MAX_LOADED_TILES"))
        .trimmed()
        .toInt(&ok);
    if (ok) {
        m_store.setMaxLoadedTiles(configuredMaxLoadedTiles);
    } else {
        m_store.setMaxLoadedTiles(kDefaultMaxLoadedTiles);
    }

    ok = false;
    const int configuredRescanIntervalMs = QString::fromLocal8Bit(qgetenv("GAEA_ELEVATION_RESCAN_INTERVAL_MS"))
        .trimmed()
        .toInt(&ok);
    m_rescan_interval_ms = ok ? std::max(0, configuredRescanIntervalMs) : kDefaultRescanIntervalMs;

    if (m_hgt_dir.trimmed().isEmpty()) {
        m_hgt_dir = resolveHgtDirectory();
    }

    refreshHgtCatalogLocked(true);
    m_initialized = true;
}

void ElevationProvider::refreshHgtCatalogLocked(bool force)
{
    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    if (!force && m_rescan_interval_ms > 0 && m_last_catalog_scan_ms > 0
        && (nowMs - m_last_catalog_scan_ms) < m_rescan_interval_ms) {
        return;
    }
    m_last_catalog_scan_ms = nowMs;

    if (m_hgt_dir.trimmed().isEmpty()) {
        m_enabled = false;
        return;
    }

    const QString oldSignature = hgtCatalogSignature(m_store.catalogMetas());
    const bool scanOk = m_store.scanDirectory(m_hgt_dir);
    const QString newSignature = hgtCatalogSignature(m_store.catalogMetas());
    m_enabled = scanOk;

    if (oldSignature != newSignature) {
        m_cache.clear();
        qInfo("[ElevationProvider] indexed %d HGT tile(s) from %s",
              m_store.catalogTileCount(),
              qPrintable(m_hgt_dir));
    } else if (force && scanOk) {
        qInfo("[ElevationProvider] indexed %d HGT tile(s) from %s",
              m_store.catalogTileCount(),
              qPrintable(m_hgt_dir));
    }

    if (!scanOk) {
        qWarning("[ElevationProvider] no usable HGT directory configured: %s",
                 qPrintable(m_hgt_dir));
    }
}

bool ElevationProvider::computeH3(double lat, double lon, int resolution, quint64& h3) const
{
    if (!isFiniteCoord(lat) || !isFiniteCoord(lon)
        || lat < -90.0 || lat > 90.0 || lon < -180.0 || lon > 180.0
        || resolution < kMinH3Resolution || resolution > kMaxH3Resolution) {
        h3 = 0;
        return false;
    }

    LatLng location;
    location.lat = degToRad(lat);
    location.lng = degToRad(lon);
    H3Index index = 0;
    if (latLngToCell(&location, resolution, &index) != E_SUCCESS) {
        h3 = 0;
        return false;
    }

    h3 = static_cast<quint64>(index);
    return h3 != 0;
}

void ElevationProvider::insertCacheLocked(quint64 h3,
                                          int resolution,
                                          const ElevationSample& sample,
                                          quint64 tick)
{
    H3CachedElevation cached;
    cached.h3 = h3;
    cached.resolution = resolution;
    cached.sample = sample;
    cached.updated_tick = tick;
    cached.last_used_tick = tick;
    m_cache.insert(h3, cached);
    trimCacheLocked();
}

void ElevationProvider::trimCacheLocked()
{
    while (m_cache.size() > m_cache_max_cells) {
        auto oldest = m_cache.begin();
        for (auto it = m_cache.begin(); it != m_cache.end(); ++it) {
            if (it.value().last_used_tick < oldest.value().last_used_tick) {
                oldest = it;
            }
        }
        m_cache.erase(oldest);
    }
}

ElevationProvider::QueryResult ElevationProvider::queryPointLocked(double lat,
                                                                   double lon,
                                                                   int resolution,
                                                                   quint64 tick,
                                                                   ElevationBatchStats& stats)
{
    QueryResult result;
    if (!computeH3(lat, lon, resolution, result.h3)) {
        result.sample.error = QStringLiteral("h3_error");
        return result;
    }
    result.h3_ok = true;

    auto cached = m_cache.find(result.h3);
    if (cached != m_cache.end() && cached.value().resolution == resolution) {
        cached.value().last_used_tick = tick;
        result.sample = cached.value().sample;
        ++stats.cache_hit;
        ++m_total_cache_hit;
        return result;
    }

    ++stats.cache_miss;
    ++m_total_cache_miss;

    if (!m_enabled) {
        result.sample.error = QStringLiteral("no_hgt_dir");
    } else {
        result.sample = m_store.sample(lat, lon);
    }

    if (result.sample.error == QStringLiteral("no_tile")) {
        ++m_no_tile_count;
    } else if (result.sample.error == QStringLiteral("void_sample")) {
        ++m_void_sample_count;
    }

    insertCacheLocked(result.h3, resolution, result.sample, tick);
    return result;
}

QJsonObject ElevationProvider::sampleToJson(const QString& id, const QueryResult& result) const
{
    QJsonObject object{
        { "ok", result.sample.ok },
        { "elev", result.sample.ok ? result.sample.elev_m : 0.0 },
        { "elev_m", result.sample.elev_m },
        { "stale", result.sample.stale }
    };

    if (!id.isEmpty()) {
        object.insert(QStringLiteral("id"), id);
    }
    if (result.h3_ok) {
        object.insert(QStringLiteral("h3"), QString::number(result.h3, 16));
    }
    if (!result.sample.source_tile.isEmpty()) {
        object.insert(QStringLiteral("source"), result.sample.source_tile);
        object.insert(QStringLiteral("source_tile"), result.sample.source_tile);
    }
    if (!result.sample.ok) {
        object.insert(QStringLiteral("error"), result.sample.error.isEmpty()
                      ? QStringLiteral("unknown")
                      : result.sample.error);
    }
    return object;
}

QJsonObject ElevationProvider::statsToJson(const ElevationBatchStats& stats) const
{
    return QJsonObject{
        { "input_count", stats.input_count },
        { "unique_h3_count", stats.unique_h3_count },
        { "cache_hit", stats.cache_hit },
        { "cache_miss", stats.cache_miss },
        { "latency_ms", stats.latency_ms }
    };
}

QJsonObject ElevationProvider::tileMetaToJson(const HgtTileMeta& meta, TileStatus status) const
{
    return QJsonObject{
        { "tile", formatTileFileName(meta.id) },
        { "south_lat", meta.id.south_lat },
        { "west_lon", meta.id.west_lon },
        { "path", meta.path },
        { "file_name", QFileInfo(meta.path).fileName() },
        { "samples", meta.samples },
        { "size_bytes", QString::number(meta.size_bytes) },
        { "status", tileStatusToString(status) },
        { "loaded", status == TileStatus::Ready },
        { "bbox", QJsonObject{
              { "south", meta.south_lat },
              { "west", meta.west_lon },
              { "north", meta.north_lat },
              { "east", meta.east_lon }
          } }
    };
}

QJsonObject ElevationProvider::prepareAreaLocked(const QJsonObject& params)
{
    double south = std::numeric_limits<double>::quiet_NaN();
    double west = std::numeric_limits<double>::quiet_NaN();
    double north = std::numeric_limits<double>::quiet_NaN();
    double east = std::numeric_limits<double>::quiet_NaN();

    if (params.contains(QStringLiteral("bbox"))) {
        const QJsonObject bbox = params.value(QStringLiteral("bbox")).toObject();
        south = jsonDoubleOrNaN(bbox, QStringLiteral("south"));
        west = jsonDoubleOrNaN(bbox, QStringLiteral("west"));
        north = jsonDoubleOrNaN(bbox, QStringLiteral("north"));
        east = jsonDoubleOrNaN(bbox, QStringLiteral("east"));
    } else if (params.contains(QStringLiteral("points"))) {
        const QJsonArray points = params.value(QStringLiteral("points")).toArray();
        for (const QJsonValue& value : points) {
            const QJsonObject point = value.toObject();
            const double lat = jsonDoubleOrNaN(point, QStringLiteral("lat"));
            const double lon = jsonDoubleOrNaN(point, QStringLiteral("lon"));
            if (!isFiniteCoord(lat) || !isFiniteCoord(lon)) {
                continue;
            }
            if (!isFiniteCoord(south) || lat < south) {
                south = lat;
            }
            if (!isFiniteCoord(north) || lat > north) {
                north = lat;
            }
            if (!isFiniteCoord(west) || lon < west) {
                west = lon;
            }
            if (!isFiniteCoord(east) || lon > east) {
                east = lon;
            }
        }
    } else {
        south = jsonDoubleOrNaN(params, QStringLiteral("south"));
        west = jsonDoubleOrNaN(params, QStringLiteral("west"));
        north = jsonDoubleOrNaN(params, QStringLiteral("north"));
        east = jsonDoubleOrNaN(params, QStringLiteral("east"));
    }

    const double marginDeg = std::max(0.0,
                                      params.value(QStringLiteral("margin_deg"))
                                          .toDouble(kDefaultPrepareMarginDeg));
    if (isFiniteCoord(south) && isFiniteCoord(west)
        && isFiniteCoord(north) && isFiniteCoord(east)) {
        south = std::max(-90.0, south - marginDeg);
        west = std::max(-180.0, west - marginDeg);
        north = std::min(90.0, north + marginDeg);
        east = std::min(180.0, east + marginDeg);
    }

    if (!isValidBbox(south, west, north, east)) {
        return QJsonObject{
            { "ok", false },
            { "error", QStringLiteral("invalid_bbox") },
            { "diagnostics", diagnosticsLocked() }
        };
    }
    if (!m_enabled) {
        return QJsonObject{
            { "ok", false },
            { "error", QStringLiteral("no_hgt_dir") },
            { "bbox", QJsonObject{
                  { "south", south },
                  { "west", west },
                  { "north", north },
                  { "east", east }
              } },
            { "diagnostics", diagnosticsLocked() }
        };
    }

    const bool retainOnly = params.value(QStringLiteral("retain_only"))
                                .toBool(params.value(QStringLiteral("retainOnly")).toBool(true));
    const QVector<HgtTileMeta> metas = m_store.tilesForBbox(south, west, north, east);
    QJsonArray tiles;
    if (metas.isEmpty()) {
        if (retainOnly) {
            m_store.preload(QVector<HgtTileMeta>(), true);
            m_cache.clear();
        }
        return QJsonObject{
            { "ok", false },
            { "error", QStringLiteral("no_tile") },
            { "bbox", QJsonObject{
                  { "south", south },
                  { "west", west },
                  { "north", north },
                  { "east", east }
              } },
            { "tiles", tiles },
            { "diagnostics", diagnosticsLocked() }
        };
    }

    const bool allReady = m_store.preload(metas, retainOnly);
    if (retainOnly) {
        m_cache.clear();
    }
    for (const HgtTileMeta& meta : metas) {
        tiles.append(tileMetaToJson(meta, m_store.statusFor(meta.id)));
    }

    return QJsonObject{
        { "ok", allReady },
        { "partial", !allReady },
        { "prepared_count", tiles.size() },
        { "retain_only", retainOnly },
        { "bbox", QJsonObject{
              { "south", south },
              { "west", west },
              { "north", north },
              { "east", east }
          } },
        { "tiles", tiles },
        { "diagnostics", diagnosticsLocked() }
    };
}

QJsonObject ElevationProvider::prepareArea(const QJsonObject& params)
{
    QMutexLocker locker(&m_mutex);
    ensureInitializedLocked();
    return prepareAreaLocked(params);
}

QJsonObject ElevationProvider::importHgtData(const QJsonObject& params)
{
    QMutexLocker locker(&m_mutex);
    ensureInitializedLocked();

    QStringList paths;
    const QString path = params.value(QStringLiteral("path")).toString().trimmed();
    if (!path.isEmpty()) {
        paths.push_back(path);
    }
    const QJsonArray pathArray = params.value(QStringLiteral("paths")).toArray();
    for (const QJsonValue& value : pathArray) {
        const QString item = value.toString().trimmed();
        if (!item.isEmpty()) {
            paths.push_back(item);
        }
    }

    if (paths.isEmpty()) {
        return QJsonObject{
            { "ok", false },
            { "error", QStringLiteral("missing_path") }
        };
    }

    QJsonArray imported;
    QJsonArray errors;
    int attempted = 0;

    auto importFile = [&](const QString& filePath) {
        ++attempted;
        HgtTileMeta meta;
        TileStatus status = TileStatus::NotLoaded;
        QString error;
        if (m_store.importFile(filePath, meta, status, error)) {
            imported.append(tileMetaToJson(meta, status));
        } else {
            errors.append(QJsonObject{
                { "path", filePath },
                { "error", error.isEmpty() ? QStringLiteral("import_failed") : error },
                { "status", tileStatusToString(status) }
            });
        }
    };

    for (const QString& itemPath : paths) {
        const QFileInfo info(itemPath);
        if (info.isDir()) {
            QDir dir(info.absoluteFilePath());
            const QFileInfoList files = dir.entryInfoList(
                QStringList{ QStringLiteral("*.hgt"), QStringLiteral("*.HGT") },
                QDir::Files | QDir::Readable,
                QDir::Name);
            if (files.isEmpty()) {
                errors.append(QJsonObject{
                    { "path", info.absoluteFilePath() },
                    { "error", QStringLiteral("no_hgt_files") }
                });
                continue;
            }
            for (const QFileInfo& fileInfo : files) {
                importFile(fileInfo.absoluteFilePath());
            }
        } else {
            importFile(itemPath);
        }
    }

    m_cache.clear();
    if (m_hgt_dir.trimmed().isEmpty()) {
        m_hgt_dir = m_store.hgtDir();
    }
    m_enabled = m_store.catalogTileCount() > 0;
    m_initialized = true;

    return QJsonObject{
        { "ok", errors.isEmpty() && imported.size() > 0 },
        { "partial", imported.size() > 0 && !errors.isEmpty() },
        { "attempted_count", attempted },
        { "imported_count", imported.size() },
        { "error_count", errors.size() },
        { "tiles", imported },
        { "errors", errors },
        { "diagnostics", diagnosticsLocked() }
    };
}

QJsonObject ElevationProvider::removeHgtData(const QJsonObject& params)
{
    QMutexLocker locker(&m_mutex);
    ensureInitializedLocked();

    HgtTileMeta removed;
    bool ok = false;

    if (params.contains(QStringLiteral("path"))) {
        const QString path = params.value(QStringLiteral("path")).toString().trimmed();
        if (path.isEmpty()) {
            return QJsonObject{
                { "ok", false },
                { "error", QStringLiteral("empty_path") }
            };
        }
        ok = m_store.removePath(path, &removed);
    } else {
        HgtTileId id;
        QString error;
        if (!tileIdFromParams(params, id, error)) {
            return QJsonObject{
                { "ok", false },
                { "error", error }
            };
        }
        ok = m_store.removeTile(id, &removed);
    }

    if (!ok) {
        return QJsonObject{
            { "ok", false },
            { "error", QStringLiteral("not_found") }
        };
    }

    m_cache.clear();
    m_enabled = m_store.catalogTileCount() > 0;
    return QJsonObject{
        { "ok", true },
        { "removed", tileMetaToJson(removed, TileStatus::Missing) },
        { "diagnostics", diagnosticsLocked() }
    };
}

QJsonObject ElevationProvider::queryHgtData(const QJsonObject& params) const
{
    QMutexLocker locker(&m_mutex);
    const_cast<ElevationProvider*>(this)->ensureInitializedLocked();

    QVector<HgtTileMeta> metas = m_store.catalogMetas();
    QVector<HgtTileMeta> filtered;

    if (params.contains(QStringLiteral("path"))) {
        const QString path = QFileInfo(params.value(QStringLiteral("path")).toString()).absoluteFilePath();
        for (const HgtTileMeta& meta : metas) {
            if (QFileInfo(meta.path).absoluteFilePath() == path) {
                filtered.push_back(meta);
            }
        }
    } else if (params.contains(QStringLiteral("lat")) && params.contains(QStringLiteral("lon"))) {
        const double lat = params.value(QStringLiteral("lat")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double lon = params.value(QStringLiteral("lon")).toDouble(std::numeric_limits<double>::quiet_NaN());
        for (const HgtTileMeta& meta : metas) {
            if (isFiniteCoord(lat) && isFiniteCoord(lon)
                && lat + kCoordEpsilon >= meta.south_lat
                && lat - kCoordEpsilon <= meta.north_lat
                && lon + kCoordEpsilon >= meta.west_lon
                && lon - kCoordEpsilon <= meta.east_lon) {
                filtered.push_back(meta);
            }
        }
    } else if (params.contains(QStringLiteral("bbox"))) {
        const QJsonObject bbox = params.value(QStringLiteral("bbox")).toObject();
        const double south = bbox.value(QStringLiteral("south")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double west = bbox.value(QStringLiteral("west")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double north = bbox.value(QStringLiteral("north")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double east = bbox.value(QStringLiteral("east")).toDouble(std::numeric_limits<double>::quiet_NaN());
        for (const HgtTileMeta& meta : metas) {
            const bool intersects = isFiniteCoord(south) && isFiniteCoord(west)
                && isFiniteCoord(north) && isFiniteCoord(east)
                && !(meta.east_lon < west
                     || meta.west_lon > east
                     || meta.north_lat < south
                     || meta.south_lat > north);
            if (intersects) {
                filtered.push_back(meta);
            }
        }
    } else if (params.contains(QStringLiteral("tile"))
               || (params.contains(QStringLiteral("south_lat")) && params.contains(QStringLiteral("west_lon")))) {
        HgtTileId id;
        QString error;
        if (!tileIdFromParams(params, id, error)) {
            return QJsonObject{
                { "ok", false },
                { "error", error }
            };
        }
        for (const HgtTileMeta& meta : metas) {
            if (meta.id.south_lat == id.south_lat && meta.id.west_lon == id.west_lon) {
                filtered.push_back(meta);
            }
        }
    } else {
        filtered = metas;
    }

    QJsonArray tiles;
    for (const HgtTileMeta& meta : filtered) {
        tiles.append(tileMetaToJson(meta, m_store.statusFor(meta.id)));
    }

    return QJsonObject{
        { "ok", true },
        { "count", tiles.size() },
        { "tiles", tiles },
        { "diagnostics", diagnosticsLocked() }
    };
}

QJsonObject ElevationProvider::query(double lat, double lon)
{
    QMutexLocker locker(&m_mutex);
    ensureInitializedLocked();

    QElapsedTimer timer;
    timer.start();
    ElevationBatchStats stats;
    stats.input_count = 1;
    ++m_query_tick;

    QueryResult result = queryPointLocked(lat, lon, m_query_res, m_query_tick, stats);
    stats.unique_h3_count = result.h3_ok ? 1 : 0;
    stats.latency_ms = timer.nsecsElapsed() / 1000000.0;
    m_last_batch_latency_ms = stats.latency_ms;

    QJsonObject response = sampleToJson(QString(), result);
    response.insert(QStringLiteral("resolution"), m_query_res);
    response.insert(QStringLiteral("stats"), statsToJson(stats));
    return response;
}

QJsonObject ElevationProvider::queryBatch(const QJsonArray& points,
                                          int resolution,
                                          quint64 tick,
                                          bool allowStale)
{
    Q_UNUSED(allowStale);

    QMutexLocker locker(&m_mutex);
    ensureInitializedLocked();

    QElapsedTimer timer;
    timer.start();
    const int boundedResolution = std::clamp(resolution, kMinH3Resolution, kMaxH3Resolution);
    const quint64 effectiveTick = tick > 0 ? tick : ++m_query_tick;

    ElevationBatchStats stats;
    stats.input_count = points.size();

    QHash<quint64, QueryResult> uniqueResults;
    QJsonArray results;
    QJsonObject snapshotEntries;

    for (int i = 0; i < points.size(); ++i) {
        const QJsonObject point = points.at(i).toObject();
        const QString id = point.value(QStringLiteral("id")).toString(QString::number(i));
        const double lat = point.value(QStringLiteral("lat")).toDouble(std::numeric_limits<double>::quiet_NaN());
        const double lon = point.value(QStringLiteral("lon")).toDouble(std::numeric_limits<double>::quiet_NaN());

        quint64 h3 = 0;
        if (!isFiniteCoord(lat) || !isFiniteCoord(lon) || !computeH3(lat, lon, boundedResolution, h3)) {
            QJsonObject errorObject = makeErrorSampleJson(id, QStringLiteral("h3_error"), h3, false);
            results.append(errorObject);
            snapshotEntries.insert(id, QJsonObject{
                                       { "agent_id", id },
                                       { "lat", lat },
                                       { "lon", lon },
                                       { "ground_elevation_m", 0.0 },
                                       { "ok", false },
                                       { "stale", false },
                                       { "error", QStringLiteral("h3_error") }
                                   });
            continue;
        }

        QueryResult result;
        auto uniqueIt = uniqueResults.find(h3);
        if (uniqueIt == uniqueResults.end()) {
            result = queryPointLocked(lat, lon, boundedResolution, effectiveTick, stats);
            uniqueResults.insert(h3, result);
        } else {
            result = uniqueIt.value();
        }

        QJsonObject resultObject = sampleToJson(id, result);
        results.append(resultObject);
        snapshotEntries.insert(id, QJsonObject{
                                   { "agent_id", id },
                                   { "lat", lat },
                                   { "lon", lon },
                                   { "ground_elevation_m", result.sample.ok ? result.sample.elev_m : 0.0 },
                                   { "ok", result.sample.ok },
                                   { "stale", result.sample.stale },
                                   { "source", result.sample.source_tile },
                                   { "error", result.sample.error }
                               });
    }

    stats.unique_h3_count = uniqueResults.size();
    stats.latency_ms = timer.nsecsElapsed() / 1000000.0;
    m_last_batch_latency_ms = stats.latency_ms;

    return QJsonObject{
        { "ok", true },
        { "resolution", boundedResolution },
        { "results", results },
        { "stats", statsToJson(stats) },
        { "snapshot", QJsonObject{
                          { "tick", QString::number(effectiveTick) },
                          { "entries", snapshotEntries }
                      } }
    };
}

QJsonObject ElevationProvider::diagnosticsLocked() const
{
    return QJsonObject{
        { "enabled", m_enabled },
        { "hgt_dir", m_hgt_dir },
        { "fixed_hgt_dir", QString::fromLatin1(kFixedHgtDirectory) },
        { "loaded_tiles", m_store.loadedTileCount() },
        { "catalog_tiles", m_store.catalogTileCount() },
        { "active_tiles", m_store.activeTileCount() },
        { "max_loaded_tiles", m_store.maxLoadedTiles() },
        { "rescan_interval_ms", m_rescan_interval_ms },
        { "last_catalog_scan_ms", QString::number(m_last_catalog_scan_ms) },
        { "query_resolution", m_query_res },
        { "cache_size", m_cache.size() },
        { "cache_max_cells", m_cache_max_cells },
        { "cache_hit", QString::number(m_total_cache_hit) },
        { "cache_miss", QString::number(m_total_cache_miss) },
        { "no_tile_count", QString::number(m_no_tile_count) },
        { "void_sample_count", QString::number(m_void_sample_count) },
        { "batch_latency_ms", m_last_batch_latency_ms }
    };
}

QJsonObject ElevationProvider::diagnostics() const
{
    QMutexLocker locker(&m_mutex);
    const_cast<ElevationProvider*>(this)->ensureInitializedLocked();
    return diagnosticsLocked();
}

int ElevationProvider::queryResolution() const
{
    QMutexLocker locker(&m_mutex);
    return m_query_res;
}

int ElevationProvider::cacheSize() const
{
    QMutexLocker locker(&m_mutex);
    return m_cache.size();
}
