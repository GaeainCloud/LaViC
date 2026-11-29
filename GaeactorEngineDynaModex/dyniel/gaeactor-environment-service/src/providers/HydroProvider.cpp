#include "HydroProvider.h"
#include <QJsonObject>
#include <QJsonArray>

QJsonObject HydroProvider::query(double lat, double lon)
{
    // 返回 GeoJSON FeatureCollection，包含一条示例河流（LineString）
    QJsonArray line;
    line.append(QJsonArray{ lon - 0.001, lat - 0.001 });
    line.append(QJsonArray{ lon,          lat });
    line.append(QJsonArray{ lon + 0.001, lat + 0.001 });

    QJsonObject geometry{
        { "type", "LineString" },
        { "coordinates", line }
    };
    QJsonObject properties{
        { "id", "H1" },
        { "type", "river" },
        { "name", "DemoRiver" }
    };
    QJsonObject feature{
        { "type", "Feature" },
        { "id", "hydro_demo_river" },
        { "geometry", geometry },
        { "geometry_name", "wkb_geometry" },
        { "properties", properties }
    };

    QJsonArray features;
    features.append(feature);
    QJsonObject collection{
        { "type", "FeatureCollection" },
        { "features", features }
    };
    return collection;
}

