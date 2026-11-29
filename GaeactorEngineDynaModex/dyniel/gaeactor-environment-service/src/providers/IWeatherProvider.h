#pragma once
#include <QJsonObject>

// 天气提供者接口：根据位置与高度返回天气模型
class IWeatherProvider {
public:
    virtual ~IWeatherProvider() = default;
    virtual QJsonObject query(double lat, double lon, double alt) = 0;
};

