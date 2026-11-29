#pragma once
#include <QJsonArray>
#include <QJsonObject>

// 高程提供者接口：返回高程与简要地形属性
class IElevationProvider {
public:
    virtual ~IElevationProvider() = default;
    virtual QJsonObject query(double lat, double lon) = 0;
    virtual QJsonObject queryBatch(const QJsonArray& points,
                                   int resolution = 10,
                                   quint64 tick = 0,
                                   bool allowStale = true) = 0;
    virtual QJsonObject prepareArea(const QJsonObject& params) = 0;
    virtual QJsonObject importHgtData(const QJsonObject& params) = 0;
    virtual QJsonObject removeHgtData(const QJsonObject& params) = 0;
    virtual QJsonObject queryHgtData(const QJsonObject& params) const = 0;
    virtual QJsonObject diagnostics() const = 0;
};
