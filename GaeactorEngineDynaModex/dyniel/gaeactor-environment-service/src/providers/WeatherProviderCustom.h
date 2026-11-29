#pragma once
#include "IWeatherProvider.h"
#include <QHash>
#include <QString>

// 自定义天气提供者：按区域ID存储与查询
class WeatherProviderCustom : public IWeatherProvider {
public:
    QJsonObject query(double lat, double lon, double alt) override;
    QJsonObject queryPath(double startLat,
                          double startLon,
                          double endLat,
                          double endLon,
                          double alt);
    bool setCustom(const QString& areaId, const QJsonObject& model);
    int areaCount() const;
    bool intersectsPath(double startLat, double startLon, double endLat, double endLon) const;
private:
    QHash<QString, QJsonObject> m_areaModels;
};
