#pragma once
#include <QJsonObject>

// 水文提供者接口：返回查询点附近水文要素
class IHydroProvider {
public:
    virtual ~IHydroProvider() = default;
    virtual QJsonObject query(double lat, double lon) = 0;
};

