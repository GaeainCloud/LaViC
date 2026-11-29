#ifndef AIRCRAFTPLANER_H
#define AIRCRAFTPLANER_H

#include <cmath>
#include <limits>
#include <utility>
#include <vector>
#include "../DynamicsExtra/common/math/line_segment2d.h"
#include "../DynamicsExtra/common/math/math_utils.h"
#include "../DynamicsExtra/common/common_util/param.h"
#include "../DynamicsExtra/common/math/vec2d.h"
namespace aircraft_taxi_planner {

struct AircraftState
{
    double x;
    double y;
    double theta;
    double v;
    double w;
};

struct Control
{
    double v;
    double w;
};

struct DynamicWindow
{
    double vmin;
    double vmax;
    double yaw_rate_min;
    double yaw_rate_max;
};

struct PolygonXYBounds
{
    double min_x = std::numeric_limits<double>::max();
    double max_x = std::numeric_limits<double>::min();
    double min_y = std::numeric_limits<double>::max();
    double max_y = std::numeric_limits<double>::min();
};

using common::math::LineSegment2d;
using common::math::Vec2d;
using Trajectory = std::vector<AircraftState>;
class AircraftPlaner
{
public:
    AircraftPlaner(const AircraftTaxiConfig& config);
    ~AircraftPlaner() {}

    bool PlanTrajectory(
        double sx, double sy, double sphi, double ex, double ey, double ephi,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList,
        Trajectory& traj);

    std::pair<Control, Trajectory> DwaControl(
        const AircraftState& curState, const AircraftState& endState,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList);

    AircraftState Motion(const AircraftState& curState, const Control& u);

private:
    DynamicWindow CalculateDynamicWindow(const AircraftState& curState);

    std::pair<Control, Trajectory> CalculateControlAndTrajectory(
        const AircraftState& curState, const DynamicWindow& dw,
        const AircraftState& endState,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList);

    Trajectory PredictTrajectory(const AircraftState& curState,
                                 const Control& u);
    double CalculateToGoalCost(const Trajectory& traj,
                               const AircraftState& endSate);

    double CalculateObstacleCost(
        const Trajectory& traj,
        const std::vector<std::vector<common::math::Vec2d>>& obstaclesList);

    bool ValidityCheck(
        const AircraftState& curState,
        const std::vector<std::vector<LineSegment2d>>& obstaclesLinesegmentsVec,
        double& minDis);

    bool HasOverlap(const AircraftState& state, const LineSegment2d& obsLine);

    std::pair<std::vector<LineSegment2d>, PolygonXYBounds>
    CalculateAircraftPolygon(const AircraftState& state);

private:
    AircraftTaxiConfig config_;
    std::vector<Vec2d> base_polygon_;
};
} // namespace aircraft_taxi_planner
#endif // AIRCRAFTPLANER_H
