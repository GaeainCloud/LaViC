#include "WeatherProviderRt.h"
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>

QJsonObject WeatherProviderRt::query(double lat, double lon, double alt)
{
    // 返回 GeoJSON Feature：点位为查询坐标，属性为天气参数
    QJsonObject properties{
        { "ts", QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
        { "temp", 20.0 },
        { "wind_speed", 3.5 },
        { "wind_dir", 180 },
        { "precipitation_type", "none" },
        { "precipitation_rate", 0.0 },
        { "visibility", 10000.0 },
        { "alt", alt }
    };
    QJsonObject geometry{
        { "type", "Point" },
        { "coordinates", QJsonArray{ lon, lat } }
    };
    QJsonObject feature{
        { "type", "Feature" },
        { "id", "weather_rt" },
        { "geometry", geometry },
        { "geometry_name", "wkb_geometry" },
        { "properties", properties }
    };
    return feature;
}

