#pragma once
#include <QJsonObject>
#include <memory>

class IBuildingProvider;
class IElevationProvider;

class CollisionEngine {
public:
    CollisionEngine();
    ~CollisionEngine();

    void setProviders(IBuildingProvider* building, IElevationProvider* elevation);
    /**
     * @brief 进行碰撞检测
     * @param params 输入参数，支持单对象或多对象
     * 格式示例:
     * {
     *   "objects": [
     *     { "id": "agent1", "lon": 104.0, "lat": 30.0, "alt": 10.0, "radius": 5.0, "warningRadius": 20.0 }
     *   ],
     *   "types": ["building", "terrain"]
     * }
     * @return 碰撞结果。如果提供了 warningRadius，结果中会包含 warning 标记。
     */
    QJsonObject check(const QJsonObject& params);

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

