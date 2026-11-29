#ifndef TRACTORPLANNER_H
#define TRACTORPLANNER_H

#include "../DynamicsExtra/common/open_space_plan_tools/hybrid_a_star.h"
#include "../DynamicsExtra/common/common_util/param.h"
#include "../DynamicsExtra/common/math/vec2d.h"

namespace TractorPlanner {
using common::open_space_plan_tools::HybridAStar;

class TractorPlanner
{
public:
    TractorPlanner(const HybridAStarConfig& config);
    ~TractorPlanner(){};

    bool PlanTrajectory(
        double sx, double sy, double sphi, double ex, double ey, double ephi,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList,
        std::vector<Point>& traj);

private:
    std::vector<double> CalculateXYbounds(
        double sx, double sy, double ex, double ey,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList);

private:
    HybridAStarConfig m_config;
    std::unique_ptr<HybridAStar> m_hybridAStarPtr;
};

} // namespace TractorPlanner

#endif // TRACTORPLANNER_H
