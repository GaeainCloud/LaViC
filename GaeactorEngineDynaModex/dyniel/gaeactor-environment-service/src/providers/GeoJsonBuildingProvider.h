#pragma once
#include "IBuildingProvider.h"
#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <vector>

class GeoJsonBuildingProvider : public IBuildingProvider {
public:
    GeoJsonBuildingProvider();
    ~GeoJsonBuildingProvider() override;

    bool loadFromFile(const QString& filePath);
    bool setCustom(const QString& areaId, const QJsonObject& geoJson);
    QJsonObject queryArea(const QJsonObject& bbox) override;
    int featureCount() const;
    int areaCount() const;
    bool intersectsPath(double startLat, double startLon, double endLat, double endLon) const;

private:
    QJsonObject m_data;
    QJsonArray m_features;
};
