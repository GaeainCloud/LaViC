#include "AircraftPushBackPlanner.h"
#include <algorithm>
#include <limits>

namespace AircraftPushBackPlanner {

namespace {
std::vector<Point>
convertToPoints(const common::open_space_plan_tools::HybridAStartResult& result)
{

    std::vector<Point> points;
    points.reserve(result.x.size()); // 预分配内存以提高效率
    for (size_t i = 0; i < result.x.size(); ++i)
    {
        Point point = {result.x[i], result.y[i], result.phi[i]};
        points.emplace_back(point);
    }

    return points;
}
} // namespace
AircraftPushBackPlanner::AircraftPushBackPlanner(
    const HybridAStarConfig& config)
    : m_config(config)
{
    m_hybridAStarPtr = std::unique_ptr<HybridAStar>(new HybridAStar(m_config));
}

bool AircraftPushBackPlanner::PlanTrajectory(
    double sx, double sy, double sphi, double sphi1, double ex, double ey,
    double ephi, double ephi1,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList,
    std::vector<Point>& traj)
{

    std::vector<double> XYbounds =
        CalculateXYbounds(sx, sy, ex, ey, obstaclesList);

    if (m_hybridAStarPtr->Plan(sx, sy, sphi, sphi1, ex, ey, ephi, ephi1,
                               XYbounds, obstaclesList, &m_result))
    {
        // INFO_LOG << "PATH PLANNING SUCCESS.";
        traj = convertToPoints(m_result);
        // INFO_LOG << "TRAJ:" << traj.size();
        return true;
    }
    else
    {
        // ERROR_LOG << "PATH_PLANNING FAIL.";
        return false;
    }
}

common::open_space_plan_tools::HybridAStartResult
AircraftPushBackPlanner::GetPathResult()
{
    return m_result;
}

std::vector<double> AircraftPushBackPlanner::CalculateXYbounds(
    double sx, double sy, double ex, double ey,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList)
{
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::min();

    for (auto& obs : obstaclesList)
    {
        for (auto& p : obs)
        {
            min_x = std::min(min_x, p.x());
            max_x = std::max(max_x, p.x());
            min_y = std::min(min_y, p.y());
            max_y = std::max(max_y, p.y());
        }
    }

    min_x = std::min(min_x, sx);
    max_x = std::max(max_x, sx);
    min_y = std::min(min_y, sy);
    max_y = std::max(max_y, sy);
    min_x = std::min(min_x, ex);
    max_x = std::max(max_x, ex);
    min_y = std::min(min_y, ey);
    max_y = std::max(max_y, ey);

    std::vector<double> XYbounds;
    XYbounds.push_back(min_x - m_config.regional_extension_length);
    XYbounds.push_back(max_x + m_config.regional_extension_length);
    XYbounds.push_back(min_y - m_config.regional_extension_length);
    XYbounds.push_back(max_y + m_config.regional_extension_length);

    return XYbounds;
}
} // namespace AircraftPushBackPlanner
