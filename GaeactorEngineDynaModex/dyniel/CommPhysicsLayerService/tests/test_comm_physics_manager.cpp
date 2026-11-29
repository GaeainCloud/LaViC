#include <QtTest>
#include "../CommPhysicalLayerServiceManager.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

class TestCommPhysicsManager : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        // Initialize any globals if needed
    }

    void testWeatherAttenuation_NoWeather() {
        phylyr::CommPhysicalLayerServiceManager manager;
        double attenuation = manager.calculateWeatherAttenuation(10e9, 120.0, 30.0, 100.0, 120.1, 30.1, 100.0);
        QCOMPARE(attenuation, 0.0);
    }

    void testWeatherAttenuation_WithWeather() {
        phylyr::CommPhysicalLayerServiceManager manager;
        
        // Create a weather polygon around the link
        QJsonObject feature;
        feature.insert("id", "storm_zone");
        feature.insert("type", "Feature");
        
        QJsonObject props;
        props.insert("precipitation_rate", 50.0); // 50 mm/h heavy rain
        feature.insert("properties", props);
        
        QJsonObject geometry;
        geometry.insert("type", "Polygon");
        
        QJsonArray ring;
        ring.append(QJsonArray({119.0, 29.0}));
        ring.append(QJsonArray({121.0, 29.0}));
        ring.append(QJsonArray({121.0, 31.0}));
        ring.append(QJsonArray({119.0, 31.0}));
        ring.append(QJsonArray({119.0, 29.0}));
        
        QJsonArray coordinates;
        coordinates.append(ring);
        geometry.insert("coordinates", coordinates);
        feature.insert("geometry", geometry);
        
        QJsonArray features;
        features.append(feature);
        
        manager.updateWeatherPolygons(features);
        
        // Link entirely inside the storm zone (approx 7.5km)
        double attenuation = manager.calculateWeatherAttenuation(20e9, 120.0, 30.0, 100.0, 120.05, 30.05, 100.0);
        QVERIFY(attenuation > 0.0);
        qDebug() << "Attenuation for 50mm/h at 20GHz over approx 7.5km:" << attenuation << "dB";
    }
};

QTEST_MAIN(TestCommPhysicsManager)
#include "test_comm_physics_manager.moc"
