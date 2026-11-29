#include "../src/collision/CollisionEngine.h"
#include "../src/providers/GeoJsonBuildingProvider.h"
#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <iomanip>
#include <iostream>

int main2(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    qDebug() << "--- Collision Engine Path Test Start ---";

    // 1. 初始化数据提供者
    GeoJsonBuildingProvider buildingProvider;
    QString geoJsonPath = "E:/Gaea/DynaModex/dyniel/gaeactor-environment-service/tests/chengdu_global_center_3000m.geojson";
    if (!buildingProvider.loadFromFile(geoJsonPath)) {
        qCritical() << "Failed to load building data from" << geoJsonPath;
        return -1;
    }

    CollisionEngine engine;
    engine.setProviders(&buildingProvider, nullptr);

    // 2. 定义测试路径
    // 修改路径使其直接穿过第一个建筑物的坐标点 [104.0910718, 30.5978137]
    double startLon = 104.0568620221747;
    double startLat = 30.56570417544259;
    double endLon = 104.06636726005934;
    double endLat = 30.57350346553261;
    
    int steps = 20;
    double radius = 5.0;         // 增大半径以增加碰撞概率
    double warningRadius = 10.0; // 增大告警半径
    double alt = 10.0;            // 降低高度，贴近地面

    qDebug() << "Simulating path from (" << startLon << "," << startLat << ") to (" << endLon << "," << endLat << ")";
    qDebug() << "Settings: Steps=" << steps << ", Radius=" << radius << "m, WarningRadius=" << warningRadius << "m";
    qDebug() << "--------------------------------------------------------------------------------";
    qDebug() << QString("%1 | %2 | %3 | %4 | %5").arg("Step", 4).arg("Longitude", 12).arg("Latitude", 12).arg("Status", 10).arg("Hits Info");

    // 3. 循环步进检测
    for (int i = 0; i <= steps; ++i) {
        double t = static_cast<double>(i) / steps;
        double currentLon = startLon + (endLon - startLon) * t;
        double currentLat = startLat + (endLat - startLat) * t;

        QJsonObject obj;
        obj["id"] = QString("step_%1").arg(i);
        obj["lon"] = currentLon;
        obj["lat"] = currentLat;
        obj["alt"] = alt;
        obj["radius"] = radius;
        obj["warningRadius"] = warningRadius;

        QJsonArray objects;
        objects.append(obj);
        QJsonObject params;
        params["objects"] = objects;

        QJsonObject result = engine.check(params);
        
        // 解析结果
        QJsonArray results = result.value("objects").toArray();
        if (results.isEmpty()) continue;

        QJsonObject resObj = results.at(0).toObject();
        bool isHit = resObj.value("hit").toBool();
        bool isWarning = resObj.value("warning").toBool();
        QJsonArray hits = resObj.value("hits").toArray();

        QString status = "SAFE";
        if (isHit) status = "!!! HIT !!!";
        else if (isWarning) status = "WARNING";

        QString hitInfo = "";
        if (!hits.isEmpty()) {
            for (const auto& hVal : hits) {
                QJsonObject h = hVal.toObject();
                QString type = h.value("type").toString();
                double dist = h.value("distance").toDouble();
                bool hHit = h.value("hit").toBool();
                hitInfo += QString("[%1:%2,d=%3m] ").arg(type).arg(hHit ? "H" : "W").arg(dist, 0, 'f', 1);
            }
        }

        qDebug() << QString("%1 | %2 | %3 | %4 | %5")
                    .arg(i, 4)
                    .arg(currentLon, 12, 'f', 7)
                    .arg(currentLat, 12, 'f', 7)
                    .arg(status, 10)
                    .arg(hitInfo);
    }

    qDebug() << "--------------------------------------------------------------------------------";
    qDebug() << "--- Collision Engine Path Test End ---";
    
    return 0;
}
