#include "AircraftPlaner.h"
#include <cmath>
#include <limits>
#include <vector>
#include "../DynamicsExtra/common/common_util/check_macros.h"
#include "../DynamicsExtra/common/math/line_segment2d.h"
#include "../DynamicsExtra/common/common_util/param.h"

namespace aircraft_taxi_planner {

constexpr double kMathEpsilon = 1e-10;

AircraftPlaner::AircraftPlaner(const AircraftTaxiConfig& config)
    : config_(config)
{
    Vec2d front_wheel = {config_.wheelbase, 0.0};
    Vec2d left_rear_wheel = {0.0, config_.rear_wheelbase / 2.0};
    Vec2d right_rear_wheel = {
        0.0,
        -config_.rear_wheelbase / 2.0,
    };
    base_polygon_ = {front_wheel, left_rear_wheel, right_rear_wheel};
}

bool AircraftPlaner::PlanTrajectory(
    double sx, double sy, double sphi, double ex, double ey, double ephi,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList,
    Trajectory& traj)
{
    AircraftState start{sx, sy, sphi, 0, 0};
    AircraftState end{ex, ey, ephi, 0, 0};
    traj.clear();
    while (true)
    {
        auto control_traj = DwaControl(start, end, obstaclesList);
        start = Motion(start, control_traj.first);
        traj.push_back(start);
        // INFO_LOG << "x: " << start.x << ", y: " << start.y
        //          << ", phi: " << start.theta;
        double dis_err = std::hypot(start.x - end.x, start.y - end.y);
        double yaw_err = start.theta - end.theta;
        if (dis_err < config_.dis_err /* && yaw_err < config_.yaw_err*/)
        {
            // INFO_LOG << "find path!";
            break;
        }
    }

    return true;
}

std::pair<Control, Trajectory> AircraftPlaner::DwaControl(
    const AircraftState& curState, const AircraftState& endState,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList)
{
    DynamicWindow dw = CalculateDynamicWindow(curState);
    return CalculateControlAndTrajectory(curState, dw, endState, obstaclesList);
}

DynamicWindow
AircraftPlaner::CalculateDynamicWindow(const AircraftState& curState)
{
    // dw from airaft speed
    DynamicWindow vs = {config_.min_speed, config_.max_speed,
                        -config_.max_yaw_rate, config_.max_yaw_rate};

    // dw from motion model
    DynamicWindow vd = {curState.v - config_.max_accel * config_.dt,
                        curState.v + config_.max_accel * config_.dt,
                        curState.w - config_.max_dyaw_rate * config_.dt,
                        curState.w + config_.max_dyaw_rate * config_.dt};

    // final, clip min and max of v and yaw
    DynamicWindow dw = {std::max(vs.vmin, vd.vmin), std::min(vs.vmax, vd.vmax),
                        std::max(vs.yaw_rate_min, vd.yaw_rate_min),
                        std::min(vs.yaw_rate_max, vd.yaw_rate_max)};

    return dw;
}

std::pair<Control, Trajectory> AircraftPlaner::CalculateControlAndTrajectory(
    const AircraftState& curState, const DynamicWindow& dw,
    const AircraftState& endState,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList)
{
    double min_cost = std::numeric_limits<double>::max();
    Control best_u{0.0f, 0.0f};
    Trajectory best_traj;

    for (double v = dw.vmin; v < dw.vmax; v += config_.v_reso)
    {
        for (double w = dw.yaw_rate_min; w < dw.yaw_rate_max;
             w += config_.yawrate_reso)
        {
            Control u{v, w};
            // DEBUG_LOG << "V: " << v << "W: " << w;
            Trajectory traj = PredictTrajectory(curState, u);
            // DEBUG_LOG << "traj END:" << traj.back().x << ", " << traj.back().y
            //           << ", " << traj.back().theta;

            double to_goal_cost =
                config_.to_goal_cost_gain * CalculateToGoalCost(traj, endState);
            double speed_cost =
                config_.speed_cost_gain * (config_.max_speed - traj.back().v);
            double ob_cost = config_.obstacle_cost_gain
                             * CalculateObstacleCost(traj, obstaclesList);

            double final_cost = to_goal_cost + speed_cost + ob_cost;
            // INFO_LOG << "to_goal_cost:" << to_goal_cost
            //          << ",speed_cost:" << speed_cost << ", ob_cost" << ob_cost;
            if (final_cost < min_cost)
            {
                min_cost = final_cost;
                best_u = u;
                best_traj = traj;
            }
        }
    }
    // DEBUG_LOG << "BEST U:" << best_u.v << ", " << best_u.w;
    // DEBUG_LOG << "BEST END:" << best_traj.back().x << ", " << best_traj.back().y
              // << ", " << best_traj.back().theta;

    return {best_u, best_traj};
}

double AircraftPlaner::CalculateToGoalCost(const Trajectory& traj,
                                           const AircraftState& endSate)
{
    double dx = endSate.x - traj.back().x;
    double dy = endSate.y - traj.back().y;

    double error_angle = std::atan2(dy, dx);
    double cost_angle = error_angle - traj.back().theta;
    double cost =
        std::abs(std::atan2(std::sin(cost_angle), std::cos(cost_angle)));

    return cost;
}

AircraftState AircraftPlaner::Motion(const AircraftState& curState,
                                     const Control& u)
{
    AircraftState new_state;
    new_state.theta =
        common::math::NormalizeAngle(curState.theta + u.w * config_.dt);
    new_state.x = curState.x + u.v * std::cos(new_state.theta) * config_.dt;
    new_state.y = curState.y + u.v * std::sin(new_state.theta) * config_.dt;
    new_state.v = u.v;
    new_state.w = u.w;

    return new_state;
}

Trajectory AircraftPlaner::PredictTrajectory(const AircraftState& curState,
                                             const Control& u)
{
    Trajectory traj = {curState};
    double time = 0.f;

    AircraftState state = curState;
    while (time <= config_.predict_time)
    {
        state = Motion(state, u);
        traj.push_back(state);
        time += config_.dt;
    }

    return traj;
}

double AircraftPlaner::CalculateObstacleCost(
    const Trajectory& traj,
    const std::vector<std::vector<common::math::Vec2d>>& obstaclesList)
{

    std::vector<std::vector<LineSegment2d>> obstacles_linesegments_vec;
    for (const auto& obstacle_vertices : obstaclesList)
    {
        size_t vertices_num = obstacle_vertices.size();
        // DEBUG_LOG << "obstacle_vertices.size(): " << vertices_num;
        std::vector<LineSegment2d> obstacle_linesegments;
        for (size_t i = 0; i < vertices_num - 1; ++i)
        {
            LineSegment2d line_segment =
                LineSegment2d(obstacle_vertices[i], obstacle_vertices[i + 1]);
            obstacle_linesegments.emplace_back(line_segment);
        }
        obstacles_linesegments_vec.emplace_back(obstacle_linesegments);
    }

    // cost is inversely proportional to closest obs along path
    double min_r = std::numeric_limits<float>::max();
    for (const AircraftState& poseState : traj)
    {
        double tmp_r;
        if (!ValidityCheck(poseState, obstacles_linesegments_vec, tmp_r))
        {
            return std::numeric_limits<float>::max();
        }
        min_r = std::min(tmp_r, min_r);
    }

    return 1.0 / min_r;
}

std::pair<std::vector<LineSegment2d>, PolygonXYBounds>
AircraftPlaner::CalculateAircraftPolygon(const AircraftState& state)
{
    double theta = state.theta;
    std::vector<Vec2d> new_polygon;
    PolygonXYBounds xy_bounds;
    for (const auto& p : base_polygon_)
    {
        double x = p.x();
        double y = p.y();
        double new_x = x * cos(theta) - y * sin(theta) + state.x;
        double new_y = x * sin(theta) + y * cos(theta) + state.y;
        new_polygon.emplace_back(new_x, new_y);
        xy_bounds.min_x = std::min(xy_bounds.min_x, new_x);
        xy_bounds.max_x = std::max(xy_bounds.max_x, new_x);
        xy_bounds.min_y = std::min(xy_bounds.min_y, new_y);
        xy_bounds.max_y = std::max(xy_bounds.max_y, new_y);
    }

    std::vector<LineSegment2d> polygon_lines;
    CHECK_GT(new_polygon.size(), 0);
    for (int i = 0; i < new_polygon.size(); ++i)
    {
        LineSegment2d line =
            i < new_polygon.size() - 1
                ? LineSegment2d(new_polygon[i], new_polygon[i + 1])
                : LineSegment2d(new_polygon[i], new_polygon[0]);
        polygon_lines.emplace_back(line);
    }

    return std::make_pair(polygon_lines, xy_bounds);
}

bool AircraftPlaner::HasOverlap(const AircraftState& state,
                                const LineSegment2d& obsLine)
{
    auto pair = CalculateAircraftPolygon(state);
    auto polygon_lines = pair.first;
    auto xy_bound = pair.second;

    if (std::fmax(obsLine.start().x(), obsLine.end().x()) < xy_bound.min_x
        || std::fmin(obsLine.start().x(), obsLine.end().x()) > xy_bound.max_x
        || std::fmax(obsLine.start().y(), obsLine.end().y()) < xy_bound.min_y
        || std::fmin(obsLine.start().y(), obsLine.end().y()) > xy_bound.max_y)
    {
        return false;
    }

    for (const auto& line : polygon_lines)
    {
        if (line.HasIntersect(obsLine))
        {
            // INFO_LOG << "has over loop!";
            // INFO_LOG << "line: " << line.DebugString();
            // INFO_LOG << "obs_line: " << obsLine.DebugString();
            return true;
        }
    }

    return false;
}

bool AircraftPlaner::ValidityCheck(
    const AircraftState& curState,
    const std::vector<std::vector<LineSegment2d>>& obstaclesLinesegmentsVec,
    double& minDis)
{
    minDis = std::numeric_limits<double>::max();
    Vec2d currentP(curState.x, curState.y);
    for (const auto& obs : obstaclesLinesegmentsVec)
    {
        for (const auto& obs_line : obs)
        {
            minDis = std::min(obs_line.DistanceTo(currentP), minDis);
            if (HasOverlap(curState, obs_line))
            {
                minDis = std::numeric_limits<double>::max();
                return false;
            }
        }
    }
    return true;
}

} // namespace aircraft_taxi_planner
