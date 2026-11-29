#ifndef AIRCRAFTPUSHBACKPLANNER_H
#define AIRCRAFTPUSHBACKPLANNER_H

#include "../DynamicsExtra/common/open_space_plan_tools/hybrid_a_star.h"
#include "../DynamicsExtra/common/common_util/param.h"
#include "../DynamicsExtra/common/math/vec2d.h"

namespace AircraftPushBackPlanner {
using common::open_space_plan_tools::HybridAStar;

class AircraftPushBackPlanner
{
public:
    AircraftPushBackPlanner(const HybridAStarConfig& config);
    ~AircraftPushBackPlanner() {};

    bool PlanTrajectory(
        double sx, double sy, double sphi, double sphi1, double ex, double ey,
        double ephi, double ephi1,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList,
        std::vector<Point>& traj);
    common::open_space_plan_tools::HybridAStartResult GetPathResult();

private:
    std::vector<double> CalculateXYbounds(
        double sx, double sy, double ex, double ey,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList);

private:
    HybridAStarConfig m_config;
    std::unique_ptr<HybridAStar> m_hybridAStarPtr;
    common::open_space_plan_tools::HybridAStartResult m_result;
};

} // namespace AircraftPushBackPlanner

#endif // AIRCRAFTPUSHBACKPLANNER_H
