

#include "hybrid_a_star.h"
#include "../common_util/check_macros.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <vector>
#include "../math/line_segment2d.h"
#include "../common_util/log.h"
#include "../math/math_utils.h"
#include "node3d.h"
#include "../common_util/param.h"

namespace common {
namespace open_space_plan_tools {

using common::math::Box2d;
using common::math::Vec2d;

class Clock
{
public:
    static double NowInSeconds()
    {
        return std::chrono::high_resolution_clock::now()
                   .time_since_epoch()
                   .count()
               / 1e9;
    }
};

HybridAStar::HybridAStar(const HybridAStarConfig& config) : config_(config)
{
    reed_shepp_generator_ =
        std::make_unique<ReedShepp>(config.tractor_param_config);
    grid_a_star_heuristic_generator_ = std::make_unique<GridSearch>(config);
    next_node_num_ = config.next_node_num;
    max_steer_angle_ = PI / 6;
    step_size_ = config.step_size;
    xy_grid_resolution_ = config.xy_grid_resolution;
    traj_forward_penalty_ = config.traj_forward_penalty;
    traj_back_penalty_ = config.traj_back_penalty;
    traj_gear_switch_penalty_ = config.traj_gear_switch_penalty;
    traj_steer_penalty_ = config.traj_steer_penalty;
    traj_steer_change_penalty_ = config.traj_steer_change_penalty;

    double wheel_base_ = config.tractor_param_config.wheel_base;
    double front_edge_to_center_ =
        config.tractor_param_config.front_edge_to_center;
    double back_edge_to_center_ =
        config.tractor_param_config.back_edge_to_center;
    double left_edge_to_center_ =
        config.tractor_param_config.left_edge_to_center;
    double right_edge_to_center_ =
        config.tractor_param_config.right_edge_to_center;
    double length_ = config.tractor_param_config.length;
    double width_ = config.tractor_param_config.width;
}

bool HybridAStar::AnalyticExpansion(std::shared_ptr<Node3d> current_node)
{
    std::shared_ptr<ReedSheppPath> reeds_shepp_to_check =
        std::make_shared<ReedSheppPath>();
    if (!reed_shepp_generator_->ShortestRSP(current_node, end_node_,
                                            reeds_shepp_to_check))
    {
        // ERROR_LOG << "ShortestRSP failed";
        return false;
    }
    if (!RSPCheck(reeds_shepp_to_check))
    {
        return false;
    }

    // INFO_LOG << "Reach the end configuration with Reed Sharp";
    // INFO_LOG << "current node x" << current_node->GetX() << ","
    //          << current_node->GetY();
    // INFO_LOG << "final node x" << end_node_->GetX() << "," << end_node_->GetY();
    // INFO_LOG << "distance "
    //          << sqrt(pow((current_node->GetX() - end_node_->GetX()), 2)
    //                  + pow((current_node->GetY() - end_node_->GetY()), 2));
    // INFO_LOG << "delta phi" << current_node->GetPhi() - end_node_->GetPhi();
    // INFO_LOG << "reed shepp set_type,gear,length";
    // for (size_t i = 0; i < reeds_shepp_to_check->segs_types.size(); i++)
    // {
    //     INFO_LOG << reeds_shepp_to_check->segs_types[i] << ", "
    //              << reeds_shepp_to_check->gear[i] << ","
    //              << reeds_shepp_to_check->segs_lengths[i];
    // }
    // INFO_LOG << reeds_shepp_to_check->x.front() << ","
    //          << reeds_shepp_to_check->y.front();
    // INFO_LOG << reeds_shepp_to_check->x.back() << ","
    //          << reeds_shepp_to_check->y.back();
    // load the whole RSP as nodes and add to the close set
    final_node_ = LoadRSPinCS(reeds_shepp_to_check, current_node);
    return true;
}

bool HybridAStar::RSPCheck(
    const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end)
{

    std::shared_ptr<Node3d> node = std::shared_ptr<Node3d>(
        new Node3d(reeds_shepp_to_end->x, reeds_shepp_to_end->y,
                   reeds_shepp_to_end->phi, XYbounds_, config_));
    return ValidityCheck(node);
}

bool HybridAStar::RSPCheckWithAircraft(
    std::shared_ptr<Node3d> current_node,
    const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end,
    std::shared_ptr<Node3d>& node)
{

    int size = reeds_shepp_to_end->x.size();
    std::vector<double> intermediate_x1;
    std::vector<double> intermediate_y1;
    std::vector<double> intermediate_phi1;
    double last_x1 = current_node->GetX1();
    double last_y1 = current_node->GetY1();
    double last_phi1 = current_node->GetPhi1();
    intermediate_x1.push_back(last_x1);
    intermediate_y1.push_back(last_y1);
    intermediate_phi1.push_back(last_phi1);
    double L = config_.tractor_param_config.wheel_base;
    double L1 = config_.aircraft_param_config.wheel_base;

    for (int i = 1; i < size; ++i)
    {
        if (std::abs(math::NormalizeAngle(last_phi1
                                          - reeds_shepp_to_end->phi[i - 1]))
            > config_.max_scissors)
        {
            // WARNING_LOG << "the current degree of articulation is greater than "
            //                "the maximum number of scissors.";
            return false;
        }
        double dl =
            std::hypot(reeds_shepp_to_end->x[i] - reeds_shepp_to_end->x[i - 1],
                       reeds_shepp_to_end->y[i] - reeds_shepp_to_end->y[i - 1]);
        double currPhi1 =
            last_phi1
            + dl / L1 * std::sin(last_phi1 - reeds_shepp_to_end->phi[i - 1]);
        double currX1 = reeds_shepp_to_end->x[i]
                        + L * std::cos(reeds_shepp_to_end->phi[i])
                        + L1 * std::cos(currPhi1);
        double currY1 = reeds_shepp_to_end->y[i]
                        + L * std::sin(reeds_shepp_to_end->phi[i])
                        + L1 * std::sin(currPhi1);

        intermediate_phi1.push_back(currPhi1);
        intermediate_x1.push_back(currX1);
        intermediate_y1.push_back(currY1);
        last_phi1 = currPhi1;
    }

    // DEBUG_LOG << "phi1[size - 1]:" << intermediate_phi1.back()
    //           << ", reeds_shepp_to_end->phi[size - 1]:"
    //           << reeds_shepp_to_end->phi.back();
    // DEBUG_LOG << "err: "
    //           << math::NormalizeAngle(intermediate_phi1.back()
    //                                   - reeds_shepp_to_end->phi.back());
    if (std::abs(math::NormalizeAngle(intermediate_phi1.back()
                                      - reeds_shepp_to_end->phi.back()))
        > config_.goal_phi1_error)
    {
        // WARNING_LOG << "the current degree of articulation is greater than "
        //                "the maximum number of goal phi1 error.";
        return false;
    }
    node = std::shared_ptr<Node3d>(
        new Node3d(reeds_shepp_to_end->x, reeds_shepp_to_end->y,
                   reeds_shepp_to_end->phi, intermediate_x1, intermediate_y1,
                   intermediate_phi1, XYbounds_, config_));
    // INFO_LOG << "CHEACK ValidityCheckWithAircraft";
    return ValidityCheckWithAircraft(node);
}

bool HybridAStar::AnalyticExpansionWithAircraft(
    std::shared_ptr<Node3d> current_node)
{
    std::shared_ptr<ReedSheppPath> reeds_shepp_to_check =
        std::make_shared<ReedSheppPath>();
    if (!reed_shepp_generator_->ShortestRSP(current_node, end_node_,
                                            reeds_shepp_to_check))
    {
        // ERROR_LOG << "ShortestRSP failed";
        return false;
    }

    if (!RSPCheckWithAircraft(current_node, reeds_shepp_to_check, final_node_))
    {
        // ERROR_LOG << "RSPCheckWithAircraft failed";
        return false;
    }

    // INFO_LOG << "Reach the end configuration with Reed Sharp";
    // INFO_LOG << "current node x" << current_node->GetX() << ","
    //          << current_node->GetY();
    // INFO_LOG << "final node x" << end_node_->GetX() << "," << end_node_->GetY();
    // INFO_LOG << "distance "
    //          << sqrt(pow((current_node->GetX() - end_node_->GetX()), 2)
    //                  + pow((current_node->GetY() - end_node_->GetY()), 2));
    // INFO_LOG << "delta phi" << current_node->GetPhi() - end_node_->GetPhi();
    // INFO_LOG << "reed shepp set_type,gear,length";
    // for (size_t i = 0; i < reeds_shepp_to_check->segs_types.size(); i++)
    // {
    //     INFO_LOG << reeds_shepp_to_check->segs_types[i] << ", "
    //              << reeds_shepp_to_check->gear[i] << ","
    //              << reeds_shepp_to_check->segs_lengths[i];
    // }
    // INFO_LOG << reeds_shepp_to_check->x.front() << ","
    //          << reeds_shepp_to_check->y.front();
    // INFO_LOG << reeds_shepp_to_check->x.back() << ","
    //          << reeds_shepp_to_check->y.back();
    // load the whole RSP as nodes and add to the close set
    // if (final_node_ == nullptr)
    // {
    //     INFO_LOG << "hfdsdhfksd";
    // }
    final_node_->SetPre(current_node);
    close_set_.emplace(final_node_->GetIndex(), final_node_);
    return true;
}

bool HybridAStar::ValidityCheck(std::shared_ptr<Node3d> node)
{
    CHECK_NOTNULL(node);
    CHECK_GT(node->GetStepSize(), 0U);

    if (obstacles_linesegments_vec_.empty())
    {
        // DEBUG_LOG << "obstacles_linesegments_vec_ is empty.";
        return true;
    }

    size_t node_step_size = node->GetStepSize();
    const auto& traversed_x = node->GetXs();
    const auto& traversed_y = node->GetYs();
    const auto& traversed_phi = node->GetPhis();

    // The first {x, y, phi} is collision free unless they are start and end
    // configuration of search problem
    size_t check_start_index = 0;
    if (node_step_size == 1)
    {
        check_start_index = 0;
    }
    else
    {
        check_start_index = 1;
    }
    // DEBUG_LOG << "XYbound :" << XYbounds_[0] << ", " << XYbounds_[1] << ", "
    //           << XYbounds_[2] << ", " << XYbounds_[3];
    for (size_t i = check_start_index; i < node_step_size; ++i)
    {
        if (traversed_x[i] > XYbounds_[1] || traversed_x[i] < XYbounds_[0]
            || traversed_y[i] > XYbounds_[3] || traversed_y[i] < XYbounds_[2])
        {
            // DEBUG_LOG << "index " << i << "not in  XYbound.";
            return false;
        }
        Box2d bounding_box =
            Node3d::GetBoundingBox(config_.tractor_param_config, traversed_x[i],
                                   traversed_y[i], traversed_phi[i]);
        // DEBUG_LOG << "obstacles_linesegments_vec_ SIZE: "
        //           << obstacles_linesegments_vec_.size();
        for (const auto& obstacle_linesegments : obstacles_linesegments_vec_)
        {
            // DEBUG_LOG << "obstacle_linesegments SIZE:"
            //           << obstacle_linesegments.size();
            for (const common::math::LineSegment2d& linesegment :
                 obstacle_linesegments)
            {
                // DEBUG_LOG << linesegment.DebugString();
                if (bounding_box.HasOverlap(linesegment))
                {
                    // DEBUG_LOG << "collision start at x: "
                    //           << linesegment.start().x();
                    // DEBUG_LOG << "collision start at y: "
                    //           << linesegment.start().y();
                    // DEBUG_LOG << "collision end at x: "
                    //           << linesegment.end().x();
                    // DEBUG_LOG << "collision end at y: "
                    //           << linesegment.end().y();
                    return false;
                }
            }
        }
    }
    return true;
}

bool HybridAStar::ValidityCheckWithAircraft(std::shared_ptr<Node3d> node)
{
    CHECK_NOTNULL(node);
    CHECK_GT(node->GetStepSize(), 0U);

    if (obstacles_linesegments_vec_.empty())
    {
        // DEBUG_LOG << "obstacles_linesegments_vec_ is empty.";
        return true;
    }

    size_t node_step_size = node->GetStepSize();
    const auto& traversed_x = node->GetXs();
    const auto& traversed_y = node->GetYs();
    const auto& traversed_phi = node->GetPhis();
    const auto& traversed_x1 = node->GetXs1();
    const auto& traversed_y1 = node->GetYs1();
    const auto& traversed_phi1 = node->GetPhis1();

    // The first {x, y, phi, phi1} is collision free unless they are start and
    // end configuration of search problem
    size_t check_start_index = 0;
    if (node_step_size == 1)
    {
        check_start_index = 0;
    }
    else
    {
        check_start_index = 1;
    }
    // DEBUG_LOG << "XYbound :" << XYbounds_[0] << ", " << XYbounds_[1] << ", "
    //           << XYbounds_[2] << ", " << XYbounds_[3];

    for (size_t i = check_start_index; i < node_step_size; ++i)
    {

        if (traversed_x[i] > XYbounds_[1] || traversed_x[i] < XYbounds_[0]
            || traversed_y[i] > XYbounds_[3] || traversed_y[i] < XYbounds_[2]
            || traversed_x1[i] > XYbounds_[1] || traversed_x1[i] < XYbounds_[0]
            || traversed_y1[i] > XYbounds_[3] || traversed_y1[i] < XYbounds_[2])
        {
            // DEBUG_LOG << "index " << i << "not in  XYbound.";
            return false;
        }
        Box2d bounding_box =
            Node3d::GetBoundingBox(config_.tractor_param_config, traversed_x[i],
                                   traversed_y[i], traversed_phi[i]);
        std::vector<math::LineSegment2d> aircPolygon =
            Node3d::GetAircraftPolygon(config_.aircraft_param_config,
                                       traversed_x1[i], traversed_y1[i],
                                       traversed_phi1[i]);
        for (const auto& obstacle_linesegments : obstacles_linesegments_vec_)
        {
            // DEBUG_LOG << "obstacle_linesegments SIZE:"
            //           << obstacle_linesegments.size();
            for (const common::math::LineSegment2d& linesegment :
                 obstacle_linesegments)
            {
                // DEBUG_LOG << linesegment.DebugString();
                if (bounding_box.HasOverlap(linesegment))
                {
                    // DEBUG_LOG << "collision start at x: "
                    //           << linesegment.start().x();
                    // DEBUG_LOG << "collision start at y: "
                    //           << linesegment.start().y();
                    // DEBUG_LOG << "collision end at x: "
                    //           << linesegment.end().x();
                    // DEBUG_LOG << "collision end at y: "
                    //           << linesegment.end().y();
                    return false;
                }

                for (const auto& line : aircPolygon)
                {
                    // INFO_LOG << line.DebugString();
                    if (line.HasIntersect(linesegment))
                    {
                        // INFO_LOG << "has over loop!";
                        // INFO_LOG << "line: " << line.DebugString();
                        // INFO_LOG << "obs_line: " << linesegment.DebugString();
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

std::shared_ptr<Node3d> HybridAStar::LoadRSPinCS(
    const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end,
    std::shared_ptr<Node3d> current_node)
{
    std::shared_ptr<Node3d> end_node = std::shared_ptr<Node3d>(
        new Node3d(reeds_shepp_to_end->x, reeds_shepp_to_end->y,
                   reeds_shepp_to_end->phi, XYbounds_, config_));
    end_node->SetPre(current_node);
    close_set_.emplace(end_node->GetIndex(), end_node);
    return end_node;
}

std::shared_ptr<Node3d>
HybridAStar::Next_node_generator(std::shared_ptr<Node3d> current_node,
                                 size_t next_node_index)
{
    double steering = 0.0;
    double traveled_distance = 0.0;
    if (next_node_index < static_cast<double>(next_node_num_) / 2)
    {
        steering = -max_steer_angle_
                   + (2 * max_steer_angle_
                      / (static_cast<double>(next_node_num_) / 2 - 1))
                         * static_cast<double>(next_node_index);
        traveled_distance = step_size_;
    }
    else
    {
        size_t index = next_node_index - next_node_num_ / 2;
        steering = -max_steer_angle_
                   + (2 * max_steer_angle_
                      / (static_cast<double>(next_node_num_) / 2 - 1))
                         * static_cast<double>(index);
        traveled_distance = -step_size_;
    }
    // take above motion primitive to generate a curve driving the car to a
    // different grid
    double arc = std::sqrt(2) * xy_grid_resolution_;
    std::vector<double> intermediate_x;
    std::vector<double> intermediate_y;
    std::vector<double> intermediate_phi;
    double last_x = current_node->GetX();
    double last_y = current_node->GetY();
    double last_phi = current_node->GetPhi();
    intermediate_x.push_back(last_x);
    intermediate_y.push_back(last_y);
    intermediate_phi.push_back(last_phi);
    for (size_t i = 0; i < arc / step_size_; ++i)
    {
        const double next_x = last_x + traveled_distance * std::cos(last_phi);
        const double next_y = last_y + traveled_distance * std::sin(last_phi);
        const double next_phi = common::math::NormalizeAngle(
            last_phi + traveled_distance / wheel_base_ * std::tan(steering));
        intermediate_x.push_back(next_x);
        intermediate_y.push_back(next_y);
        intermediate_phi.push_back(next_phi);
        last_x = next_x;
        last_y = next_y;
        last_phi = next_phi;
    }
    // CHECK if the vehicle runs outside of XY boundary
    if (intermediate_x.back() > XYbounds_[1]
        || intermediate_x.back() < XYbounds_[0]
        || intermediate_y.back() > XYbounds_[3]
        || intermediate_y.back() < XYbounds_[2])
    {
        return nullptr;
    }
    std::shared_ptr<Node3d> next_node = std::shared_ptr<Node3d>(new Node3d(
        intermediate_x, intermediate_y, intermediate_phi, XYbounds_, config_));
    next_node->SetPre(current_node);
    next_node->SetDirec(traveled_distance > 0.0);
    next_node->SetSteer(steering);
    return next_node;
}

std::shared_ptr<Node3d> HybridAStar::Next_node_generator_with_aircraf(
    std::shared_ptr<Node3d> current_node, size_t next_node_index)
{
    double steering = 0.0;
    double traveled_distance = 0.0;
    if (next_node_index < static_cast<double>(next_node_num_) / 2)
    {
        steering = -max_steer_angle_
                   + (2 * max_steer_angle_
                      / (static_cast<double>(next_node_num_) / 2 - 1))
                         * static_cast<double>(next_node_index);
        traveled_distance = step_size_;
    }
    else
    {
        size_t index = next_node_index - next_node_num_ / 2;
        steering = -max_steer_angle_
                   + (2 * max_steer_angle_
                      / (static_cast<double>(next_node_num_) / 2 - 1))
                         * static_cast<double>(index);
        traveled_distance = -step_size_;
    }
    // take above motion primitive to generate a curve driving the car to a
    // different grid
    double arc = std::sqrt(2) * xy_grid_resolution_;
    std::vector<double> intermediate_x;
    std::vector<double> intermediate_y;
    std::vector<double> intermediate_phi;
    std::vector<double> intermediate_x1;
    std::vector<double> intermediate_y1;
    std::vector<double> intermediate_phi1;
    double last_x = current_node->GetX();
    double last_y = current_node->GetY();
    double last_phi = current_node->GetPhi();
    double last_x1 = current_node->GetX1();
    double last_y1 = current_node->GetY1();
    double last_phi1 = current_node->GetPhi1();
    intermediate_x.push_back(last_x);
    intermediate_y.push_back(last_y);
    intermediate_phi.push_back(last_phi);
    intermediate_x1.push_back(last_x1);
    intermediate_y1.push_back(last_y1);
    intermediate_phi1.push_back(last_phi1);
    double L1 = config_.aircraft_param_config.wheel_base;
    for (size_t i = 0; i < arc / step_size_; ++i)
    {
        const double next_x = last_x + traveled_distance * std::cos(last_phi);
        const double next_y = last_y + traveled_distance * std::sin(last_phi);
        const double next_phi = common::math::NormalizeAngle(
            last_phi + traveled_distance / wheel_base_ * std::tan(steering));
        const double next_phi1 = common::math::NormalizeAngle(
            last_phi1
            + traveled_distance / L1 * std::sin(last_phi1 - last_phi));

        double phiErr = next_phi1 - next_phi;
        if (std::abs(math::NormalizeAngle(next_phi1 - next_phi))
            > config_.max_scissors)
        {
            // WARNING_LOG << "this node phi error > config_.max_scissors.";
            return nullptr;
        }
        const double next_x1 = next_x + wheel_base_ * std::cos(last_phi)
                               + L1 * std::cos(last_phi1);
        const double next_y1 = next_y + wheel_base_ * std::sin(last_phi)
                               + L1 * std::sin(last_phi1);
        intermediate_x.push_back(next_x);
        intermediate_y.push_back(next_y);
        intermediate_phi.push_back(next_phi);
        intermediate_x1.push_back(next_x1);
        intermediate_y1.push_back(next_y1);
        intermediate_phi1.push_back(next_phi1);
        last_x = next_x;
        last_y = next_y;
        last_phi = next_phi;
        last_x1 = next_x1;
        last_y1 = next_y1;
        last_phi1 = next_phi1;
    }
    // CHECK if the vehicle runs outside of XY boundary
    if (intermediate_x.back() > XYbounds_[1]
        || intermediate_x.back() < XYbounds_[0]
        || intermediate_y.back() > XYbounds_[3]
        || intermediate_y.back() < XYbounds_[2]
        || intermediate_x1.back() > XYbounds_[1]
        || intermediate_x1.back() < XYbounds_[0]
        || intermediate_y1.back() > XYbounds_[3]
        || intermediate_y1.back() < XYbounds_[2])
    {
        return nullptr;
    }
    std::shared_ptr<Node3d> next_node = std::shared_ptr<Node3d>(new Node3d(
        intermediate_x, intermediate_y, intermediate_phi, intermediate_x1,
        intermediate_y1, intermediate_phi1, XYbounds_, config_));
    next_node->SetPre(current_node);
    next_node->SetDirec(traveled_distance > 0.0);
    next_node->SetSteer(steering);
    return next_node;
}

void HybridAStar::CalculateNodeCost(std::shared_ptr<Node3d> current_node,
                                    std::shared_ptr<Node3d> next_node)
{
    // INFO_LOG << "current_node->GetTrajCost(): " << current_node->GetTrajCost();
    // INFO_LOG << "TrajCost(current_node, next_node): "
    //          << TrajCost(current_node, next_node);
    next_node->SetTrajCost(current_node->GetTrajCost()
                           + TrajCost(current_node, next_node));
    // evaluate heuristic cost
    double optimal_path_cost = 0.0;
    optimal_path_cost += HoloObstacleHeuristic(next_node);
    // INFO_LOG << "HoloObstacleHeuristic(next_node) "
    //          << HoloObstacleHeuristic(next_node);
    // INFO_LOG << "optimal_path_cost" << optimal_path_cost;
    next_node->SetHeuCost(optimal_path_cost);
}

double HybridAStar::TrajCost(std::shared_ptr<Node3d> current_node,
                             std::shared_ptr<Node3d> next_node)
{
    // evaluate cost on the trajectory and add current cost
    double piecewise_cost = 0.0;
    if (next_node->GetDirec())
    {
        piecewise_cost += static_cast<double>(next_node->GetStepSize() - 1)
                          * step_size_ * traj_forward_penalty_;
    }
    else
    {
        piecewise_cost += static_cast<double>(next_node->GetStepSize() - 1)
                          * step_size_ * traj_back_penalty_;
    }
    if (current_node->GetDirec() != next_node->GetDirec())
    {
        piecewise_cost += traj_gear_switch_penalty_;
    }
    piecewise_cost += traj_steer_penalty_ * std::abs(next_node->GetSteer());
    piecewise_cost +=
        traj_steer_change_penalty_
        * std::abs(next_node->GetSteer() - current_node->GetSteer());
    return piecewise_cost;
}

double HybridAStar::HoloObstacleHeuristic(std::shared_ptr<Node3d> next_node)
{
    if (config_.is_aircraft_pushback_planner)
    {
        // INFO_LOG << "X: " << next_node->GetX1() << ", y:" << next_node->GetY1();
        return grid_a_star_heuristic_generator_->CheckDpMap(next_node->GetX1(),
                                                            next_node->GetY1());
    }
    return grid_a_star_heuristic_generator_->CheckDpMap(next_node->GetX(),
                                                        next_node->GetY());
}

bool HybridAStar::GetResult(HybridAStartResult* result)
{
    std::shared_ptr<Node3d> current_node = final_node_;
    std::vector<double> hybrid_a_x;
    std::vector<double> hybrid_a_y;
    std::vector<double> hybrid_a_phi;
    while (current_node->GetPreNode() != nullptr)
    {
        std::vector<double> x = current_node->GetXs();
        std::vector<double> y = current_node->GetYs();
        std::vector<double> phi = current_node->GetPhis();
        if (x.empty() || y.empty() || phi.empty())
        {
            // ERROR_LOG << "result size CHECK failed";
            return false;
        }
        if (x.size() != y.size() || x.size() != phi.size())
        {
            // ERROR_LOG << "states sizes are not equal";
            return false;
        }
        std::reverse(x.begin(), x.end());
        std::reverse(y.begin(), y.end());
        std::reverse(phi.begin(), phi.end());
        x.pop_back();
        y.pop_back();
        phi.pop_back();
        hybrid_a_x.insert(hybrid_a_x.end(), x.begin(), x.end());
        hybrid_a_y.insert(hybrid_a_y.end(), y.begin(), y.end());
        hybrid_a_phi.insert(hybrid_a_phi.end(), phi.begin(), phi.end());
        current_node = current_node->GetPreNode();
    }
    hybrid_a_x.push_back(current_node->GetX());
    hybrid_a_y.push_back(current_node->GetY());
    hybrid_a_phi.push_back(current_node->GetPhi());
    std::reverse(hybrid_a_x.begin(), hybrid_a_x.end());
    std::reverse(hybrid_a_y.begin(), hybrid_a_y.end());
    std::reverse(hybrid_a_phi.begin(), hybrid_a_phi.end());
    (*result).x = hybrid_a_x;
    (*result).y = hybrid_a_y;
    (*result).phi = hybrid_a_phi;

    if (!GetTemporalProfile(result))
    {
        // ERROR_LOG << "GetSpeedProfile from Hybrid Astar path fails";
        return false;
    }

    if (result->x.size() != result->y.size()
        || result->x.size() != result->phi.size())
    {
        // ERROR_LOG << "state sizes not equal, "
        //           << "result->x.size(): " << result->x.size()
        //           << " result->y.size()" << result->y.size()
        //           << " result->phi.size()" << result->phi.size();
        return false;
    }

    return true;
}

bool HybridAStar::GetResultWithAircraft(HybridAStartResult* result)
{
    std::shared_ptr<Node3d> current_node = final_node_;
    std::vector<double> hybrid_a_x;
    std::vector<double> hybrid_a_y;
    std::vector<double> hybrid_a_phi;
    std::vector<double> hybrid_a_phi1;
    while (current_node->GetPreNode() != nullptr)
    {
        std::vector<double> x = current_node->GetXs();
        std::vector<double> y = current_node->GetYs();
        std::vector<double> phi = current_node->GetPhis();
        std::vector<double> phi1 = current_node->GetPhis1();
        if (x.empty() || y.empty() || phi.empty() || phi1.empty())
        {
            // ERROR_LOG << "result size CHECK failed";
            return false;
        }
        if (x.size() != y.size() || x.size() != phi.size()
            || x.size() != phi1.size())
        {
            // ERROR_LOG << "states sizes are not equal";
            return false;
        }
        std::reverse(x.begin(), x.end());
        std::reverse(y.begin(), y.end());
        std::reverse(phi.begin(), phi.end());
        std::reverse(phi1.begin(), phi1.end());
        x.pop_back();
        y.pop_back();
        phi.pop_back();
        phi1.pop_back();
        hybrid_a_x.insert(hybrid_a_x.end(), x.begin(), x.end());
        hybrid_a_y.insert(hybrid_a_y.end(), y.begin(), y.end());
        hybrid_a_phi.insert(hybrid_a_phi.end(), phi.begin(), phi.end());
        hybrid_a_phi1.insert(hybrid_a_phi1.end(), phi1.begin(), phi1.end());
        current_node = current_node->GetPreNode();
    }
    hybrid_a_x.push_back(current_node->GetX());
    hybrid_a_y.push_back(current_node->GetY());
    hybrid_a_phi.push_back(current_node->GetPhi());
    hybrid_a_phi1.push_back(current_node->GetPhi1());
    std::reverse(hybrid_a_x.begin(), hybrid_a_x.end());
    std::reverse(hybrid_a_y.begin(), hybrid_a_y.end());
    std::reverse(hybrid_a_phi.begin(), hybrid_a_phi.end());
    std::reverse(hybrid_a_phi1.begin(), hybrid_a_phi1.end());
    (*result).x = hybrid_a_x;
    (*result).y = hybrid_a_y;
    (*result).phi = hybrid_a_phi;
    (*result).phi1 = hybrid_a_phi1;

    if (!GetTemporalProfileWithAircraft(result))
    {
        // ERROR_LOG << "GetSpeedProfile from Hybrid Astar path fails";
        return false;
    }

    if (result->x.size() != result->y.size()
        || result->x.size() != result->phi.size()
        || result->x.size() != result->phi1.size())
    {
        // ERROR_LOG << "state sizes not equal, "
        //           << "result->x.size(): " << result->x.size()
        //           << " result->y.size()" << result->y.size()
        //           << " result->phi.size()" << result->phi.size()
        //           << " result->phi1.size()" << result->phi1.size();
        return false;
    }

    return true;
}

bool HybridAStar::TrajectoryPartition(
    const HybridAStartResult& result,
    std::vector<HybridAStartResult>* partitioned_result)
{
    const auto& x = result.x;
    const auto& y = result.y;
    const auto& phi = result.phi;
    if (x.size() != y.size() || x.size() != phi.size())
    {
        // ERROR_LOG
        //     << "states sizes are not equal when do trajectory partitioning "
        //        "of Hybrid A Star result";
        return false;
    }

    size_t horizon = x.size();
    partitioned_result->clear();
    partitioned_result->emplace_back();
    auto* current_traj = &(partitioned_result->back());
    double heading_angle = phi.front();
    const Vec2d init_tracking_vector(x[1] - x[0], y[1] - y[0]);
    double tracking_angle = init_tracking_vector.Angle();
    bool current_gear =
        std::abs(common::math::NormalizeAngle(tracking_angle - heading_angle))
        < (PI_2);
    for (size_t i = 0; i < horizon - 1; ++i)
    {
        heading_angle = phi[i];
        const Vec2d tracking_vector(x[i + 1] - x[i], y[i + 1] - y[i]);
        tracking_angle = tracking_vector.Angle();
        bool gear = std::abs(common::math::NormalizeAngle(tracking_angle
                                                          - heading_angle))
                    < (PI_2);
        if (gear != current_gear)
        {
            current_traj->x.push_back(x[i]);
            current_traj->y.push_back(y[i]);
            current_traj->phi.push_back(phi[i]);
            partitioned_result->emplace_back();
            current_traj = &(partitioned_result->back());
            current_gear = gear;
        }
        current_traj->x.push_back(x[i]);
        current_traj->y.push_back(y[i]);
        current_traj->phi.push_back(phi[i]);
    }
    current_traj->x.push_back(x.back());
    current_traj->y.push_back(y.back());
    current_traj->phi.push_back(phi.back());

    const auto start_timestamp = std::chrono::system_clock::now();

    const auto end_timestamp = std::chrono::system_clock::now();
    std::chrono::duration<double> diff = end_timestamp - start_timestamp;
    // DEBUG_LOG << "speed profile total time: " << diff.count() * 1000.0
    //           << " ms.";
    return true;
}

bool HybridAStar::TrajectoryPartitionWithAircraft(
    const HybridAStartResult& result,
    std::vector<HybridAStartResult>* partitioned_result)
{
    const auto& x = result.x;
    const auto& y = result.y;
    const auto& phi = result.phi;
    const auto& phi1 = result.phi1;
    if (x.size() != y.size() || x.size() != phi.size()
        || x.size() != phi1.size())
    {
        // ERROR_LOG
        //     << "states sizes are not equal when do trajectory partitioning "
        //        "of Hybrid A Star result";
        return false;
    }

    size_t horizon = x.size();
    partitioned_result->clear();
    partitioned_result->emplace_back();
    auto* current_traj = &(partitioned_result->back());
    double heading_angle = phi.front();
    const Vec2d init_tracking_vector(x[1] - x[0], y[1] - y[0]);
    double tracking_angle = init_tracking_vector.Angle();
    bool current_gear =
        std::abs(common::math::NormalizeAngle(tracking_angle - heading_angle))
        < (PI_2);
    for (size_t i = 0; i < horizon - 1; ++i)
    {
        heading_angle = phi[i];
        const Vec2d tracking_vector(x[i + 1] - x[i], y[i + 1] - y[i]);
        tracking_angle = tracking_vector.Angle();
        bool gear = std::abs(common::math::NormalizeAngle(tracking_angle
                                                          - heading_angle))
                    < (PI_2);
        if (gear != current_gear)
        {
            current_traj->x.push_back(x[i]);
            current_traj->y.push_back(y[i]);
            current_traj->phi.push_back(phi[i]);
            current_traj->phi1.push_back(phi1[i]);
            partitioned_result->emplace_back();
            current_traj = &(partitioned_result->back());
            current_gear = gear;
        }
        current_traj->x.push_back(x[i]);
        current_traj->y.push_back(y[i]);
        current_traj->phi.push_back(phi[i]);
        current_traj->phi1.push_back(phi1[i]);
    }
    current_traj->x.push_back(x.back());
    current_traj->y.push_back(y.back());
    current_traj->phi.push_back(phi.back());
    current_traj->phi1.push_back(phi1.back());

    const auto start_timestamp = std::chrono::system_clock::now();

    const auto end_timestamp = std::chrono::system_clock::now();
    std::chrono::duration<double> diff = end_timestamp - start_timestamp;
    // DEBUG_LOG << "speed profile total time: " << diff.count() * 1000.0
    //           << " ms.";
    return true;
}
bool HybridAStar::GetTemporalProfile(HybridAStartResult* result)
{
    std::vector<HybridAStartResult> partitioned_results;
    if (!TrajectoryPartition(*result, &partitioned_results))
    {
        // ERROR_LOG << "TrajectoryPartition fail";
        return false;
    }
    // DEBUG_LOG << "PARTION SIZE " << partitioned_results.size();
    HybridAStartResult stitched_result;
    for (const auto& result : partitioned_results)
    {
        std::copy(result.x.begin(), result.x.end() - 1,
                  std::back_inserter(stitched_result.x));
        std::copy(result.y.begin(), result.y.end() - 1,
                  std::back_inserter(stitched_result.y));
        std::copy(result.phi.begin(), result.phi.end() - 1,
                  std::back_inserter(stitched_result.phi));
    }
    stitched_result.x.push_back(partitioned_results.back().x.back());
    stitched_result.y.push_back(partitioned_results.back().y.back());
    stitched_result.phi.push_back(partitioned_results.back().phi.back());
    *result = stitched_result;
    return true;
}

bool HybridAStar::GetTemporalProfileWithAircraft(HybridAStartResult* result)
{
    std::vector<HybridAStartResult> partitioned_results;
    if (!TrajectoryPartitionWithAircraft(*result, &partitioned_results))
    {
        // ERROR_LOG << "TrajectoryPartition fail";
        return false;
    }
    // DEBUG_LOG << "PARTION SIZE " << partitioned_results.size();
    HybridAStartResult stitched_result;
    for (const auto& result : partitioned_results)
    {
        std::copy(result.x.begin(), result.x.end() - 1,
                  std::back_inserter(stitched_result.x));
        std::copy(result.y.begin(), result.y.end() - 1,
                  std::back_inserter(stitched_result.y));
        std::copy(result.phi.begin(), result.phi.end() - 1,
                  std::back_inserter(stitched_result.phi));
        std::copy(result.phi1.begin(), result.phi1.end() - 1,
                  std::back_inserter(stitched_result.phi1));
    }
    stitched_result.x.push_back(partitioned_results.back().x.back());
    stitched_result.y.push_back(partitioned_results.back().y.back());
    stitched_result.phi.push_back(partitioned_results.back().phi.back());
    stitched_result.phi1.push_back(partitioned_results.back().phi1.back());
    // stitched_result.v.push_back(partitioned_results.back().v.back());
    *result = stitched_result;
    return true;
}

bool HybridAStar::Plan(
    double sx, double sy, double sphi, double ex, double ey, double ephi,
    const std::vector<double>& XYbounds,
    const std::vector<std::vector<common::math::Vec2d>>& obstacles_vertices_vec,
    HybridAStartResult* result)
{
    // clear containers
    open_set_.clear();
    close_set_.clear();
    open_pq_ = decltype(open_pq_)();
    final_node_ = nullptr;
    std::vector<std::vector<common::math::LineSegment2d>>
        obstacles_linesegments_vec;
    for (const auto& obstacle_vertices : obstacles_vertices_vec)
    {
        size_t vertices_num = obstacle_vertices.size();
        // DEBUG_LOG << "obstacle_vertices.size(): " << vertices_num;
        std::vector<common::math::LineSegment2d> obstacle_linesegments;
        for (size_t i = 0; i < vertices_num - 1; ++i)
        {
            common::math::LineSegment2d line_segment =
                common::math::LineSegment2d(obstacle_vertices[i],
                                            obstacle_vertices[i + 1]);
            obstacle_linesegments.emplace_back(line_segment);
        }
        obstacles_linesegments_vec.emplace_back(obstacle_linesegments);
    }
    obstacles_linesegments_vec_ = std::move(obstacles_linesegments_vec);

    std::cout << "roi boundary" << std::endl;
    for (auto vec : obstacles_linesegments_vec_)
    {
        for (auto linesg : vec)
        {
            // DEBUG_LOG << linesg.start().x() << "," << linesg.start().y();
            // DEBUG_LOG << linesg.end().x() << "," << linesg.end().y();
        }
    }
    // DEBUG_LOG << "--vehicle start box";
    Vec2d sposition(sx, sy);
    Vec2d svec_to_center((front_edge_to_center_ - back_edge_to_center_) / 2.0,
                         (left_edge_to_center_ - right_edge_to_center_) / 2.0);
    Vec2d scenter(sposition + svec_to_center.rotate(sphi));
    Box2d sbox(scenter, sphi, length_, width_);
    // for (auto corner : sbox.GetAllCorners())
    //     DEBUG_LOG << corner.x() << "," << corner.y();
    // DEBUG_LOG << "--vehicle end box";
    Vec2d eposition(ex, ey);
    Vec2d evec_to_center((front_edge_to_center_ - back_edge_to_center_) / 2.0,
                         (left_edge_to_center_ - right_edge_to_center_) / 2.0);
    Vec2d ecenter(eposition + evec_to_center.rotate(ephi));
    Box2d ebox(ecenter, ephi, length_, width_);
    for (auto corner : ebox.GetAllCorners())
        std::cout << corner.x() << "," << corner.y() << std::endl;
    // load XYbounds
    // DEBUG_LOG << "--";
    // DEBUG_LOG << "XYbounds";
    // DEBUG_LOG << XYbounds[0] << ", " << XYbounds[1];
    // DEBUG_LOG << XYbounds[2] << ", " << XYbounds[3];
    XYbounds_ = XYbounds;
    // load nodes and obstacles
    start_node_.reset(new Node3d(sx, sy, sphi, XYbounds_, config_));
    end_node_.reset(new Node3d(ex, ey, ephi, XYbounds_, config_));
    // INFO_LOG << "start node" << sx << "," << sy << "," << sphi;
    // INFO_LOG << "end node " << ex << "," << ey << "," << ephi;
    if (!ValidityCheck(start_node_))
    {
        // ERROR_LOG << "start_node in collision with obstacles";
        // ERROR_LOG << start_node_->GetX() << "," << start_node_->GetY() << ","
        //           << start_node_->GetPhi();

        return false;
    }
    if (!ValidityCheck(end_node_))
    {
        // ERROR_LOG << "end_node in collision with obstacles";
        return false;
    }
    double map_time = Clock::NowInSeconds();
    grid_a_star_heuristic_generator_->GenerateDpMap(
        ex, ey, XYbounds_, obstacles_linesegments_vec_);
    // DEBUG_LOG << "map time " << Clock::NowInSeconds() - map_time;
    // load open set, pq
    open_set_.emplace(start_node_->GetIndex(), start_node_);
    open_pq_.emplace(start_node_->GetIndex(), start_node_->GetCost());
    // Hybrid A* begins
    size_t explored_node_num = 0;
    double astar_start_time = Clock::NowInSeconds();
    double heuristic_time = 0.0;
    double rs_time = 0.0;
    while (!open_pq_.empty())
    {
        // take out the lowest cost neighboring node
        const std::string current_id = open_pq_.top().first;
        open_pq_.pop();
        std::shared_ptr<Node3d> current_node = open_set_[current_id];
        // CHECK if an analystic curve could be connected from current
        // configuration to the end configuration without collision. if so,
        // search ends.
        const double rs_start_time = Clock::NowInSeconds();
        if (AnalyticExpansion(current_node))
        {
            break;
        }
        const double rs_end_time = Clock::NowInSeconds();
        rs_time += rs_end_time - rs_start_time;
        close_set_.emplace(current_node->GetIndex(), current_node);
        for (size_t i = 0; i < next_node_num_; ++i)
        {
            std::shared_ptr<Node3d> next_node =
                Next_node_generator(current_node, i);
            // boundary CHECK failure handle
            if (next_node == nullptr)
            {
                continue;
            }
            // CHECK if the node is already in the close set
            if (close_set_.find(next_node->GetIndex()) != close_set_.end())
            {
                continue;
            }
            // collision CHECK
            if (!ValidityCheck(next_node))
            {
                continue;
            }
            if (open_set_.find(next_node->GetIndex()) == open_set_.end())
            {
                explored_node_num++;
                const double start_time = Clock::NowInSeconds();
                CalculateNodeCost(current_node, next_node);
                const double end_time = Clock::NowInSeconds();
                heuristic_time += end_time - start_time;
                open_set_.emplace(next_node->GetIndex(), next_node);
                open_pq_.emplace(next_node->GetIndex(), next_node->GetCost());
            }
        }
    }
    if (final_node_ == nullptr)
    {
        // ERROR_LOG << "Hybrid A searching return null ptr(open_set ran out)";
        return false;
    }
    if (!GetResult(result))
    {
        // ERROR_LOG << "GetResult failed";
        return false;
    }
    // DEBUG_LOG << "explored node num is " << explored_node_num;
    // DEBUG_LOG << "heuristic time is " << heuristic_time;
    // DEBUG_LOG << "reed shepp time is " << rs_time;
    // DEBUG_LOG << "hybrid astar total time is "
    //           << Clock::NowInSeconds() - astar_start_time;
    return true;
}

bool HybridAStar::Plan(
    double sx, double sy, double sphi, double sphi1, double ex, double ey,
    double ephi, double ephi1, const std::vector<double>& XYbounds,
    const std::vector<std::vector<common::math::Vec2d>>& obstacles_vertices_vec,
    HybridAStartResult* result)
{
    // clear containers
    open_set_.clear();
    close_set_.clear();
    open_pq_ = decltype(open_pq_)();
    final_node_ = nullptr;
    std::vector<std::vector<common::math::LineSegment2d>>
        obstacles_linesegments_vec;
    for (const auto& obstacle_vertices : obstacles_vertices_vec)
    {
        size_t vertices_num = obstacle_vertices.size();
        // DEBUG_LOG << "obstacle_vertices.size(): " << vertices_num;
        std::vector<common::math::LineSegment2d> obstacle_linesegments;
        for (size_t i = 0; i < vertices_num - 1; ++i)
        {
            common::math::LineSegment2d line_segment =
                common::math::LineSegment2d(obstacle_vertices[i],
                                            obstacle_vertices[i + 1]);
            obstacle_linesegments.emplace_back(line_segment);
        }
        obstacles_linesegments_vec.emplace_back(obstacle_linesegments);
    }
    obstacles_linesegments_vec_ = std::move(obstacles_linesegments_vec);

    std::cout << "roi boundary" << std::endl;
    for (auto vec : obstacles_linesegments_vec_)
    {
        for (auto linesg : vec)
        {
            // DEBUG_LOG << linesg.start().x() << "," << linesg.start().y();
            // DEBUG_LOG << linesg.end().x() << "," << linesg.end().y();
        }
    }
    // DEBUG_LOG << "--vehicle start box";
    Vec2d sposition(sx, sy);
    Vec2d svec_to_center((front_edge_to_center_ - back_edge_to_center_) / 2.0,
                         (left_edge_to_center_ - right_edge_to_center_) / 2.0);
    Vec2d scenter(sposition + svec_to_center.rotate(sphi));
    Box2d sbox(scenter, sphi, length_, width_);
    // for (auto corner : sbox.GetAllCorners())
    //     DEBUG_LOG << corner.x() << "," << corner.y();
    // DEBUG_LOG << "--vehicle end box";
    Vec2d eposition(ex, ey);
    Vec2d evec_to_center((front_edge_to_center_ - back_edge_to_center_) / 2.0,
                         (left_edge_to_center_ - right_edge_to_center_) / 2.0);
    Vec2d ecenter(eposition + evec_to_center.rotate(ephi));
    Box2d ebox(ecenter, ephi, length_, width_);
    for (auto corner : ebox.GetAllCorners())
        std::cout << corner.x() << "," << corner.y() << std::endl;
    // load XYbounds
    // DEBUG_LOG << "--";
    // DEBUG_LOG << "XYbounds";
    // DEBUG_LOG << XYbounds[0] << ", " << XYbounds[1];
    // DEBUG_LOG << XYbounds[2] << ", " << XYbounds[3];
    XYbounds_ = XYbounds;
    // load nodes and obstacles
    start_node_.reset(new Node3d(sx, sy, sphi, sphi1, XYbounds_, config_));
    end_node_.reset(new Node3d(ex, ey, ephi, ephi1, XYbounds_, config_));
    // INFO_LOG << "start node" << sx << "," << sy << "," << sphi << "," << sphi1;
    // INFO_LOG << "end node " << ex << "," << ey << "," << ephi << "," << ephi1;
    if (!ValidityCheckWithAircraft(start_node_))
    {
        // ERROR_LOG << "start_node in collision with obstacles";
        // ERROR_LOG << start_node_->GetX() << "," << start_node_->GetY() << ","
        //           << start_node_->GetPhi();

        return false;
    }
    if (!ValidityCheckWithAircraft(end_node_))
    {
        // ERROR_LOG << "end_node in collision with obstacles";
        return false;
    }
    double map_time = Clock::NowInSeconds();
    grid_a_star_heuristic_generator_->GenerateDpMap(
        end_node_->GetX1(), end_node_->GetY1(), XYbounds_,
        obstacles_linesegments_vec_);
    // DEBUG_LOG << "map time " << Clock::NowInSeconds() - map_time;
    // load open set, pq
    open_set_.emplace(start_node_->GetIndex(), start_node_);
    open_pq_.emplace(start_node_->GetIndex(), start_node_->GetCost());
    // Hybrid A* begins
    size_t explored_node_num = 0;
    double astar_start_time = Clock::NowInSeconds();
    double heuristic_time = 0.0;
    double rs_time = 0.0;
    while (!open_pq_.empty())
    {
        // take out the lowest cost neighboring node
        const std::string current_id = open_pq_.top().first;
        open_pq_.pop();
        std::shared_ptr<Node3d> current_node = open_set_[current_id];
        const double rs_start_time = Clock::NowInSeconds();
        if (AnalyticExpansionWithAircraft(current_node))
        {
            // INFO_LOG << "AnalyticExpansionWithAircraft IS TRUE";
            break;
        }
        const double rs_end_time = Clock::NowInSeconds();
        rs_time += rs_end_time - rs_start_time;
        close_set_.emplace(current_node->GetIndex(), current_node);
        for (size_t i = 0; i < next_node_num_; ++i)
        {
            std::shared_ptr<Node3d> next_node =
                Next_node_generator_with_aircraf(current_node, i);

            // boundary CHECK failure handle
            if (next_node == nullptr)
            {
                continue;
            }

            // DEBUG_LOG << "node :" << next_node->DebugString();

            // CHECK if the node is already in the close set
            if (close_set_.find(next_node->GetIndex()) != close_set_.end())
            {
                continue;
            }
            // collision CHECK
            if (!ValidityCheckWithAircraft(next_node))
            {
                continue;
            }
            if (open_set_.find(next_node->GetIndex()) == open_set_.end())
            {
                explored_node_num++;
                // DEBUG_LOG << "explored_node_num :" << explored_node_num;
                const double start_time = Clock::NowInSeconds();
                CalculateNodeCost(current_node, next_node);
                const double end_time = Clock::NowInSeconds();
                heuristic_time += end_time - start_time;
                open_set_.emplace(next_node->GetIndex(), next_node);
                open_pq_.emplace(next_node->GetIndex(), next_node->GetCost());
            }
            // WARNING_LOG << "node :" << next_node->DebugString();
            // WARNING_LOG << "COST: " << next_node->GetCost();
        }
    }
    if (final_node_ == nullptr)
    {
        // ERROR_LOG << "Hybrid A searching return null ptr(open_set ran out)";
        return false;
    }
    if (!GetResultWithAircraft(result))
    {
        // ERROR_LOG << "GetResult failed";
        return false;
    }
    // DEBUG_LOG << "explored node num is " << explored_node_num;
    // DEBUG_LOG << "heuristic time is " << heuristic_time;
    // DEBUG_LOG << "reed shepp time is " << rs_time;
    // DEBUG_LOG << "hybrid astar total time is "
    //           << Clock::NowInSeconds() - astar_start_time;
    return true;
}
} // namespace open_space_plan_tools
} // namespace common
