#include "../src/providers/ElevationProvider.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QThread>
#include <QtGlobal>
#include <cmath>
#include <functional>
#include <iostream>

namespace {

constexpr int kSamples = 1201;
constexpr qint16 kVoid = -32768;

bool expect(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << std::endl;
        return false;
    }
    return true;
}

bool near(double actual, double expected, double tolerance, const char* message)
{
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "FAIL: " << message << " actual=" << actual << " expected=" << expected << std::endl;
        return false;
    }
    return true;
}

bool writeHgt(const QString& path, const std::function<qint16(int, int)>& generator)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }

    QByteArray rowBytes;
    rowBytes.resize(kSamples * 2);
    for (int row = 0; row < kSamples; ++row) {
        for (int col = 0; col < kSamples; ++col) {
            const quint16 value = static_cast<quint16>(generator(row, col));
            rowBytes[col * 2] = static_cast<char>((value >> 8) & 0xff);
            rowBytes[col * 2 + 1] = static_cast<char>(value & 0xff);
        }
        if (file.write(rowBytes) != rowBytes.size()) {
            return false;
        }
    }
    return true;
}

bool writeBadSize(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write("bad") == 3;
}

QJsonArray identicalPoints(int count, double lat, double lon)
{
    QJsonArray points;
    for (int i = 0; i < count; ++i) {
        points.append(QJsonObject{
            { "id", QStringLiteral("same_%1").arg(i) },
            { "lat", lat },
            { "lon", lon }
        });
    }
    return points;
}

QJsonArray gridPoints(int count)
{
    QJsonArray points;
    for (int i = 0; i < count; ++i) {
        const int row = i / 50;
        const int col = i % 50;
        points.append(QJsonObject{
            { "id", QStringLiteral("grid_%1").arg(i) },
            { "lat", 0.05 + row * 0.02 },
            { "lon", 0.05 + col * 0.018 }
        });
    }
    return points;
}

bool testFileNameParsing()
{
    HgtTileId id;
    bool ok = true;
    ok &= expect(HgtTileCatalog::parseTileFileName(QStringLiteral("N29E104.hgt"), id)
                 && id.south_lat == 29 && id.west_lon == 104,
                 "N29E104.hgt parse");
    ok &= expect(HgtTileCatalog::parseTileFileName(QStringLiteral("S01W001.hgt"), id)
                 && id.south_lat == -1 && id.west_lon == -1,
                 "S01W001.hgt parse");
    ok &= expect(HgtTileCatalog::parseTileFileName(QStringLiteral("N00E000.hgt"), id)
                 && id.south_lat == 0 && id.west_lon == 0,
                 "N00E000.hgt parse");
    ok &= expect(!HgtTileCatalog::parseTileFileName(QStringLiteral("bad.hgt"), id),
                 "bad.hgt rejected");
    ok &= expect(!HgtTileCatalog::parseTileFileName(QStringLiteral("N91E000.hgt"), id),
                 "N91E000.hgt rejected");
    ok &= expect(!HgtTileCatalog::parseTileFileName(QStringLiteral("N29E181.hgt"), id),
                 "N29E181.hgt rejected");
    return ok;
}

bool testFileSizeRecognition()
{
    bool ok = true;
    ok &= expect(HgtTileCatalog::samplesForFileSize(1201LL * 1201LL * 2LL) == 1201,
                 "1201 file size recognized");
    ok &= expect(HgtTileCatalog::samplesForFileSize(3601LL * 3601LL * 2LL) == 3601,
                 "3601 file size recognized");
    ok &= expect(HgtTileCatalog::samplesForFileSize(3) == 0,
                 "bad file size rejected");
    return ok;
}

bool testGridMapping()
{
    HgtTileMeta meta;
    meta.south_lat = 29.0;
    meta.west_lon = 104.0;
    meta.north_lat = 30.0;
    meta.east_lon = 105.0;
    meta.samples = 1201;

    bool ok = true;
    HgtGridCoord coord = HgtTile::gridPosition(meta, 30.0, 104.0);
    ok &= near(coord.row, 0.0, 1e-9, "north-west row");
    ok &= near(coord.col, 0.0, 1e-9, "north-west col");
    coord = HgtTile::gridPosition(meta, 29.0, 104.0);
    ok &= near(coord.row, 1200.0, 1e-9, "south-west row");
    ok &= near(coord.col, 0.0, 1e-9, "south-west col");
    coord = HgtTile::gridPosition(meta, 30.0, 105.0);
    ok &= near(coord.row, 0.0, 1e-9, "north-east row");
    ok &= near(coord.col, 1200.0, 1e-9, "north-east col");
    coord = HgtTile::gridPosition(meta, 29.0, 105.0);
    ok &= near(coord.row, 1200.0, 1e-9, "south-east row");
    ok &= near(coord.col, 1200.0, 1e-9, "south-east col");
    coord = HgtTile::gridPosition(meta, 29.5, 104.5);
    ok &= near(coord.row, 600.0, 1e-9, "center row");
    ok &= near(coord.col, 600.0, 1e-9, "center col");
    return ok;
}

bool testSamplingAndErrors(const QString& dirPath)
{
    HgtTileStore store;
    bool ok = true;
    ok &= expect(store.scanDirectory(dirPath), "scan HGT test directory");

    const HgtTile* tile = store.tileFor(0.9999, 0.0001);
    ok &= expect(tile && tile->status == TileStatus::Ready, "load N00E000.hgt");
    ok &= expect(tile && tile->valueAt(0, 0) == 100, "big-endian h00");
    ok &= expect(tile && tile->valueAt(0, 1) == 200, "big-endian h01");
    ok &= expect(tile && tile->valueAt(1, 0) == 300, "big-endian h10");
    ok &= expect(tile && tile->valueAt(1, 1) == 500, "big-endian h11");

    const double step = 1.0 / static_cast<double>(kSamples - 1);
    ElevationSample sample = store.sample(1.0, 0.0);
    ok &= expect(sample.ok, "sample at h00 ok");
    ok &= near(sample.elev_m, 100.0, 1e-6, "sample at h00 value");
    sample = store.sample(1.0 - step, step);
    ok &= expect(sample.ok, "sample at h11 ok");
    ok &= near(sample.elev_m, 500.0, 1e-6, "sample at h11 value");
    sample = store.sample(1.0 - step * 0.5, step * 0.5);
    ok &= expect(sample.ok, "bilinear center ok");
    ok &= near(sample.elev_m, 275.0, 1e-6, "bilinear center value");

    sample = store.sample(1.0 - step * 2.0, step * 2.0);
    ok &= expect(sample.ok, "real zero sample ok");
    ok &= near(sample.elev_m, 0.0, 1e-6, "real zero preserved");

    sample = store.sample(1.0, 1.0001);
    ok &= expect(!sample.ok && sample.error == QStringLiteral("void_sample"),
                 "void sample rejected");

    sample = store.sample(0.5, 2.5);
    ok &= expect(!sample.ok && sample.error == QStringLiteral("invalid_tile"),
                 "invalid-size tile rejected");

    sample = store.sample(20.0, 20.0);
    ok &= expect(!sample.ok && sample.error == QStringLiteral("no_tile"),
                 "missing tile rejected");

    return ok;
}

bool testProviderApiAndCache(const QString& dirPath)
{
    qputenv("GAEA_ELEVATION_CACHE_MAX_CELLS", QByteArray("1000"));
    qputenv("GAEA_ELEVATION_MAX_LOADED_TILES", QByteArray("8"));
    ElevationProvider provider;
    bool ok = true;
    ok &= expect(provider.configureHgtDirectory(dirPath), "configure provider HGT directory");

    QJsonObject single = provider.query(1.0, 0.0);
    ok &= expect(single.value("ok").toBool(false), "getElevationAt-style query ok");
    ok &= expect(single.contains("elev"), "legacy elev field exists");
    ok &= expect(single.contains("elev_m"), "diagnostic elev_m field exists");
    ok &= expect(single.value("source").toString() == QStringLiteral("N00E000.hgt"), "source tile returned");

    single = provider.query(20.0, 20.0);
    ok &= expect(!single.value("ok").toBool(true)
                 && single.value("error").toString() == QStringLiteral("no_tile"),
                 "missing tile is structured error");

    ElevationProvider cacheProvider;
    ok &= expect(cacheProvider.configureHgtDirectory(dirPath), "configure cache provider HGT directory");

    QJsonObject batch = cacheProvider.queryBatch(identicalPoints(100, 1.0, 0.0), 10, 42, true);
    QJsonObject stats = batch.value("stats").toObject();
    ok &= expect(batch.value("ok").toBool(false), "batch response ok");
    ok &= expect(stats.value("input_count").toInt() == 100, "batch input count");
    ok &= expect(stats.value("unique_h3_count").toInt() == 1, "identical points dedupe to one H3");
    ok &= expect(stats.value("cache_miss").toInt() == 1, "first batch misses once");
    ok &= expect(batch.value("results").toArray().size() == 100, "batch returns every input");
    ok &= expect(batch.value("snapshot").toObject().value("tick").toString() == QStringLiteral("42"),
                 "snapshot tick returned");

    batch = cacheProvider.queryBatch(identicalPoints(100, 1.0, 0.0), 10, 43, true);
    stats = batch.value("stats").toObject();
    ok &= expect(stats.value("cache_hit").toInt() == 1, "second batch hits cache once");
    ok &= expect(stats.value("cache_miss").toInt() == 0, "second batch has no miss");

    batch = cacheProvider.queryBatch(gridPoints(100), 10, 44, true);
    stats = batch.value("stats").toObject();
    ok &= expect(stats.value("unique_h3_count").toInt() > 50, "distributed points mostly unique");

    cacheProvider.queryBatch(gridPoints(2000), 10, 45, true);
    ok &= expect(cacheProvider.cacheSize() <= 1000, "cache respects capacity");

    double maxLatencyMs = 0.0;
    for (int tick = 0; tick < 30; ++tick) {
        QElapsedTimer timer;
        timer.start();
        cacheProvider.queryBatch(gridPoints(100), 10, 1000 + tick, true);
        maxLatencyMs = std::max(maxLatencyMs, timer.nsecsElapsed() / 1000000.0);
    }
    ok &= expect(maxLatencyMs < 50.0, "100 agents * 30 ticks stays under 50ms hard limit");

    const QJsonObject diagnostics = cacheProvider.diagnostics();
    ok &= expect(diagnostics.contains("enabled")
                 && diagnostics.contains("hgt_dir")
                 && diagnostics.contains("loaded_tiles")
                 && diagnostics.contains("query_resolution")
                 && diagnostics.contains("cache_size")
                 && diagnostics.contains("cache_hit")
                 && diagnostics.contains("cache_miss")
                 && diagnostics.contains("no_tile_count")
                 && diagnostics.contains("void_sample_count")
                 && diagnostics.contains("batch_latency_ms")
                 && diagnostics.contains("rescan_interval_ms")
                 && diagnostics.contains("last_catalog_scan_ms"),
                 "diagnostic fields exist");

    return ok;
}

bool testPrepareAreaAndTileRetention(const QString& dirPath)
{
    qputenv("GAEA_ELEVATION_MAX_LOADED_TILES", QByteArray("1"));

    ElevationProvider provider;
    bool ok = true;
    ok &= expect(provider.configureHgtDirectory(dirPath), "configure prepare-area provider HGT directory");

    QJsonObject prepared = provider.prepareArea(QJsonObject{
        { "bbox", QJsonObject{
              { "south", 0.2 },
              { "west", 0.2 },
              { "north", 0.8 },
              { "east", 1.2 }
          } },
        { "margin_deg", 0.0 },
        { "retain_only", true }
    });
    ok &= expect(prepared.value("ok").toBool(false), "prepareArea bbox ok");
    ok &= expect(prepared.value("prepared_count").toInt() == 2, "prepareArea loads intersecting tiles");
    QJsonObject diagnostics = prepared.value("diagnostics").toObject();
    ok &= expect(diagnostics.value("active_tiles").toInt() == 2, "prepareArea active tile count");
    ok &= expect(diagnostics.value("loaded_tiles").toInt() == 2, "prepareArea loaded tile count");
    ok &= expect(diagnostics.value("max_loaded_tiles").toInt() == 1, "configured loaded tile cap reported");

    QJsonObject sample = provider.query(0.5, 2.5);
    ok &= expect(!sample.value("ok").toBool(true)
                     && sample.value("error").toString() == QStringLiteral("invalid_tile"),
                 "outside AOI temporary invalid tile is sampled without evicting active AOI");
    diagnostics = provider.diagnostics();
    ok &= expect(diagnostics.value("active_tiles").toInt() == 2, "active AOI retained after outside query");

    prepared = provider.prepareArea(QJsonObject{
        { "bbox", QJsonObject{
              { "south", 20.0 },
              { "west", 20.0 },
              { "north", 20.1 },
              { "east", 20.1 }
          } },
        { "margin_deg", 0.0 },
        { "retain_only", true }
    });
    ok &= expect(!prepared.value("ok").toBool(true)
                     && prepared.value("error").toString() == QStringLiteral("no_tile"),
                 "prepareArea missing tile reports no_tile");
    diagnostics = prepared.value("diagnostics").toObject();
    ok &= expect(diagnostics.value("active_tiles").toInt() == 0, "missing prepareArea clears active AOI");
    ok &= expect(diagnostics.value("loaded_tiles").toInt() == 0, "missing prepareArea unloads previous AOI");

    return ok;
}

bool testDelayedHgtAvailability()
{
    qputenv("GAEA_ELEVATION_RESCAN_INTERVAL_MS", QByteArray("1"));

    QTemporaryDir delayedDir;
    ElevationProvider provider;
    bool ok = true;
    ok &= expect(delayedDir.isValid(), "delayed HGT temporary directory");
    ok &= expect(provider.configureHgtDirectory(delayedDir.path()),
                 "configure delayed empty HGT directory");

    QJsonObject listed = provider.queryHgtData(QJsonObject{});
    ok &= expect(listed.value("count").toInt(-1) == 0, "delayed HGT initially empty");

    const QString lateHgt = delayedDir.filePath(QStringLiteral("N00E000.hgt"));
    ok &= expect(writeHgt(lateHgt, [](int, int) -> qint16 { return 123; }),
                 "write delayed HGT after provider initialization");

    QThread::msleep(5);
    listed = provider.queryHgtData(QJsonObject{});
    ok &= expect(listed.value("count").toInt(-1) == 1, "delayed HGT discovered by rescan");

    const QJsonObject sample = provider.query(0.5, 0.5);
    ok &= expect(sample.value("ok").toBool(false), "delayed HGT can be sampled");
    ok &= near(sample.value("elev_m").toDouble(), 123.0, 1e-6, "delayed HGT sample value");

    qunsetenv("GAEA_ELEVATION_RESCAN_INTERVAL_MS");
    return ok;
}

bool testImportRemoveQueryApi(const QString& validHgtPath, const QString& invalidHgtPath)
{
    qunsetenv("GAEA_HGT_DIR");
    qunsetenv("GAEA_DATA_DIR");

    QTemporaryDir emptyDir;
    ElevationProvider provider;
    bool ok = true;
    ok &= expect(emptyDir.isValid(), "temporary empty HGT directory");
    ok &= expect(provider.configureHgtDirectory(emptyDir.path()), "configure empty HGT directory");

    QJsonObject listed = provider.queryHgtData(QJsonObject{});
    ok &= expect(listed.value("ok").toBool(false), "queryHgtData empty provider ok");
    ok &= expect(listed.value("count").toInt(-1) == 0, "queryHgtData empty provider count");

    QJsonObject imported = provider.importHgtData(QJsonObject{
        { "path", invalidHgtPath }
    });
    ok &= expect(!imported.value("ok").toBool(true), "invalid HGT import rejected");
    ok &= expect(imported.value("error_count").toInt() == 1, "invalid import reports one error");
    ok &= expect(imported.value("errors").toArray().first().toObject().value("error").toString()
                     == QStringLiteral("invalid_size"),
                 "invalid import reports invalid_size");

    imported = provider.importHgtData(QJsonObject{
        { "path", validHgtPath }
    });
    ok &= expect(imported.value("ok").toBool(false), "valid HGT import ok");
    ok &= expect(imported.value("imported_count").toInt() == 1, "valid import count");
    ok &= expect(imported.value("tiles").toArray().first().toObject().value("tile").toString()
                     == QStringLiteral("N00E000.hgt"),
                 "valid import tile name");

    listed = provider.queryHgtData(QJsonObject{
        { "tile", QStringLiteral("N00E000") }
    });
    ok &= expect(listed.value("count").toInt() == 1, "queryHgtData tile selector");
    ok &= expect(listed.value("tiles").toArray().first().toObject().value("status").toString()
                     == QStringLiteral("ready"),
                 "queryHgtData status ready");

    listed = provider.queryHgtData(QJsonObject{
        { "lat", 0.5 },
        { "lon", 0.5 }
    });
    ok &= expect(listed.value("count").toInt() == 1, "queryHgtData point selector");

    QJsonObject sample = provider.query(1.0, 0.0);
    ok &= expect(sample.value("ok").toBool(false), "imported HGT can be sampled");
    ok &= near(sample.value("elev_m").toDouble(), 100.0, 1e-6, "imported HGT sample value");

    QJsonObject removed = provider.removeHgtData(QJsonObject{
        { "tile", QStringLiteral("N00E000.hgt") }
    });
    ok &= expect(removed.value("ok").toBool(false), "removeHgtData tile ok");
    ok &= expect(removed.value("removed").toObject().value("tile").toString()
                     == QStringLiteral("N00E000.hgt"),
                 "removeHgtData removed tile");

    listed = provider.queryHgtData(QJsonObject{});
    ok &= expect(listed.value("count").toInt(-1) == 0, "queryHgtData empty after remove");
    sample = provider.query(1.0, 0.0);
    ok &= expect(!sample.value("ok").toBool(true)
                     && sample.value("error").toString() == QStringLiteral("no_hgt_dir"),
                 "removed HGT no longer samples");

    return ok;
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QTemporaryDir dir;
    if (!dir.isValid()) {
        std::cerr << "FAIL: temporary directory" << std::endl;
        return 1;
    }

    const QString n00e000 = dir.filePath(QStringLiteral("N00E000.hgt"));
    const QString n00e001 = dir.filePath(QStringLiteral("N00E001.hgt"));
    const QString n00e002 = dir.filePath(QStringLiteral("N00E002.hgt"));

    const bool wroteFiles =
        writeHgt(n00e000, [](int row, int col) -> qint16 {
            if (row == 0 && col == 0) return 100;
            if (row == 0 && col == 1) return 200;
            if (row == 1 && col == 0) return 300;
            if (row == 1 && col == 1) return 500;
            return 0;
        })
        && writeHgt(n00e001, [](int row, int col) -> qint16 {
            if (row == 0 && col == 0) return kVoid;
            return 10;
        })
        && writeBadSize(n00e002);

    if (!wroteFiles) {
        std::cerr << "FAIL: write HGT fixtures" << std::endl;
        return 1;
    }

    bool ok = true;
    ok &= testFileNameParsing();
    ok &= testFileSizeRecognition();
    ok &= testGridMapping();
    ok &= testSamplingAndErrors(dir.path());
    ok &= testProviderApiAndCache(dir.path());
    ok &= testPrepareAreaAndTileRetention(dir.path());
    ok &= testDelayedHgtAvailability();
    ok &= testImportRemoveQueryApi(n00e000, n00e002);

    if (!ok) {
        return 1;
    }

    std::cout << "PASS: elevation HGT/H3 tests" << std::endl;
    return 0;
}
