#pragma once
#include "IHydroProvider.h"

// 水文数据适配（占位实现）
class HydroProvider : public IHydroProvider {
public:
    QJsonObject query(double lat, double lon) override;
};

