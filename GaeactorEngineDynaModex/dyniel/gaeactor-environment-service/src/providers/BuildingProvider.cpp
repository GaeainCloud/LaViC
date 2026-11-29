#include "BuildingProvider.h"
#include <QJsonObject>
#include <QJsonArray>

QJsonObject BuildingProvider::queryArea(const QJsonObject& bbox)
{
    // 返回 GeoJSON FeatureCollection，示例特征参考用户提供格式
    QJsonArray coordinates;
    QJsonArray ring;
    ring.append(QJsonArray{ 118.79495029999998, 32.03793090000002 });
    ring.append(QJsonArray{ 118.79520549999998, 32.03787899999996 });
    ring.append(QJsonArray{ 118.7953003,         32.038213799999994 });
    ring.append(QJsonArray{ 118.79516390000005,  32.03824150000001 });
    ring.append(QJsonArray{ 118.79509640000003,  32.03800300000001 });
    ring.append(QJsonArray{ 118.79497749999999,  32.03802720000001 });
    ring.append(QJsonArray{ 118.79495029999998,  32.03793090000002 });

    QJsonArray polygon;
    polygon.append(ring);
    QJsonArray multipolygon;
    multipolygon.append(polygon);

    QJsonObject geometry{
        { "type", "MultiPolygon" },
        { "coordinates", multipolygon }
    };
    QJsonObject properties{
        { "ogc_fid", 146415308 },
        { "source", "osm" },
        { "id", "318173176" },
        { "height", 13.3166694641113 },
        { "var", 1.56304168701172 },
        { "region", "CHN" }
    };
    QJsonObject feature{
        { "type", "Feature" },
        { "id", "lod1_global.fid-7b0a6173_19940ee370b_-20a" },
        { "geometry", geometry },
        { "geometry_name", "wkb_geometry" },
        { "properties", properties }
    };

    QJsonArray features;
    features.append(feature);

    QJsonObject collection{
        { "type", "FeatureCollection" },
        { "bbox", bbox },
        { "features", features }
    };
    return collection;
}

