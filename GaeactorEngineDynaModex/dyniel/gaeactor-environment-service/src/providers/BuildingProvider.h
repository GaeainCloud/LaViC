#pragma once
#include "IBuildingProvider.h"

// 建筑物数据适配（占位实现）
class BuildingProvider : public IBuildingProvider {
public:
    QJsonObject queryArea(const QJsonObject& bbox) override;
};

