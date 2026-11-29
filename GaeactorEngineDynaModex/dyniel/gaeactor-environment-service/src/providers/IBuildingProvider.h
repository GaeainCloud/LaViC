#pragma once
#include <QJsonObject>

// 建筑物提供者接口：按区域返回要素摘要
class IBuildingProvider {
public:
    virtual ~IBuildingProvider() = default;
    virtual QJsonObject queryArea(const QJsonObject& bbox) = 0;
};

