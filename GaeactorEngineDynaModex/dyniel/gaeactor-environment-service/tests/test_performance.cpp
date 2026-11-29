#include "../src/collision/CollisionEngine.h"
#include "../src/providers/GeoJsonBuildingProvider.h"
#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QElapsedTimer>
#include <random>
#include <vector>

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    qDebug() << "--- Collision Engine Performance Test ---";

    GeoJsonBuildingProvider buildingProvider;
    QString geoJsonPath = "E:/Gaea/DynaModex/dyniel/gaeactor-environment-service/tests/chengdu_global_center_3000m.geojson";
    if (!buildingProvider.loadFromFile(geoJsonPath)) {
        qCritical() << "Failed to load building data";
        return -1;
    }

    CollisionEngine engine;
    engine.setProviders(&buildingProvider, nullptr);

    // Prepare 100 agents
    const int agentCount = 100;
    const int iterations = 200; // Simulate 1 second at 200Hz
    
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> lonDist(104.0900, 104.0920);
    std::uniform_real_distribution<double> latDist(30.5970, 30.5990);

    QJsonArray initialObjects;
    for (int i = 0; i < agentCount; ++i) {
        QJsonObject obj;
        obj["id"] = QString("agent_%1").arg(i);
        obj["lon"] = lonDist(rng);
        obj["lat"] = latDist(rng);
        obj["alt"] = 10.0;
        obj["radius"] = 2.0;
        obj["warningRadius"] = 20.0;
        initialObjects.append(obj);
    }

    qDebug() << "Starting performance test: " << agentCount << " agents, " << iterations << " iterations.";

    QElapsedTimer timer;
    timer.start();

    long long totalCheckTime = 0;
    int totalHits = 0;

    for (int i = 0; i < iterations; ++i) {
        QJsonObject params;
        params["objects"] = initialObjects;
        params["types"] = QJsonArray{ "building" };
        
        QElapsedTimer frameTimer;
        frameTimer.start();
        
        QJsonObject result = engine.check(params);
        
        totalCheckTime += frameTimer.nsecsElapsed();
        
        if (result.value("hit").toBool()) {
            totalHits++;
        }
        
        // Slightly move agents for next iteration
        for (int j = 0; j < initialObjects.size(); ++j) {
            QJsonObject obj = initialObjects[j].toObject();
            obj["lon"] = obj.value("lon").toDouble() + 0.00001;
            initialObjects[j] = obj;
        }
    }

    double totalTimeMs = timer.elapsed();
    double avgFrameTimeMs = (totalCheckTime / 1000000.0) / iterations;
    double opsPerSec = (iterations * agentCount) / (totalTimeMs / 1000.0);

    qDebug() << "------------------------------------------";
    qDebug() << "Total Time: " << totalTimeMs << " ms";
    qDebug() << "Average Frame Time: " << avgFrameTimeMs << " ms";
    qDebug() << "Frequency (Hz): " << (1000.0 / avgFrameTimeMs);
    qDebug() << "Operations per second: " << opsPerSec;
    qDebug() << "Total Hit frames: " << totalHits;
    qDebug() << "------------------------------------------";

    if (avgFrameTimeMs <= 5.0) {
        qDebug() << "SUCCESS: Performance target met (<= 5ms per 100 agents).";
    } else {
        qDebug() << "FAILURE: Performance target NOT met (> 5ms per 100 agents).";
    }

    return 0;
}
