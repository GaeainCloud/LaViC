#pragma once
#include "IWeatherProvider.h"

// 实时天气提供者（占位实现：返回固定模型或接入外部源）
class WeatherProviderRt : public IWeatherProvider {
public:
    QJsonObject query(double lat, double lon, double alt) override;
};

