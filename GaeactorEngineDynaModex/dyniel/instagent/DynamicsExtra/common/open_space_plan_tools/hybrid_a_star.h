
#pragma once

#include <algorithm>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "grid_search.h"
#include "../common_util/log.h"
#include "../math/math_utils.h"
#include "node3d.h"
#include "reeds_shepp.h"
#include "instagent_export_globals.h"

namespace common {
namespace open_space_plan_tools {
struct INSTAGENT_EXPORT HybridAStartResult
{
    std::vector<double> x;
    std::vector<double> y;
    std::vector<double> phi;
    std::vector<double> v;
    std::vector<double> a;
    std::vector<double> steer;
    std::vector<double> accumulated_s;

    std::vector<double> phi1;
};

class INSTAGENT_EXPORT HybridAStar
{
public:
    explicit HybridAStar(const HybridAStarConfig& config);
    virtual ~HybridAStar() = default;
    bool Plan(double sx, double sy, double sphi, double ex, double ey,
              double ephi, const std::vector<double>& XYbounds,
              const std::vector<std::vector<common::math::Vec2d>>&
                  obstacles_vertices_vec,
              HybridAStartResult* result);
    bool Plan(double sx, double sy, double sphi, double sphi1, double ex,
              double ey, double ephi, double ephi1,
              const std::vector<double>& XYbounds,
              const std::vector<std::vector<common::math::Vec2d>>&
                  obstacles_vertices_vec,
              HybridAStartResult* result);
    bool
    TrajectoryPartition(const HybridAStartResult& result,
                        std::vector<HybridAStartResult>* partitioned_result);
    bool TrajectoryPartitionWithAircraft(
        const HybridAStartResult& result,
        std::vector<HybridAStartResult>* partitioned_result);

private:
    bool AnalyticExpansion(std::shared_ptr<Node3d> current_node);
    bool AnalyticExpansionWithAircraft(std::shared_ptr<Node3d> current_node);
    // CHECK collision and validity
    bool ValidityCheck(std::shared_ptr<Node3d> node);
    bool ValidityCheckWithAircraft(std::shared_ptr<Node3d> node);
    // CHECK Reeds Shepp path collision and validity
    bool RSPCheck(const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end);
    bool RSPCheckWithAircraft(
        std::shared_ptr<Node3d> current_node,
        const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end,
        std::shared_ptr<Node3d>& node);
    // load the whole RSP as nodes and add to the close set
    std::shared_ptr<Node3d>
    LoadRSPinCS(const std::shared_ptr<ReedSheppPath> reeds_shepp_to_end,
                std::shared_ptr<Node3d> current_node);
    std::shared_ptr<Node3d>
    Next_node_generator(std::shared_ptr<Node3d> current_node,
                        size_t next_node_index);
    std::shared_ptr<Node3d>
    Next_node_generator_with_aircraf(std::shared_ptr<Node3d> current_node,
                                     size_t next_node_index);
    void CalculateNodeCost(std::shared_ptr<Node3d> current_node,
                           std::shared_ptr<Node3d> next_node);
    double TrajCost(std::shared_ptr<Node3d> current_node,
                    std::shared_ptr<Node3d> next_node);
    double HoloObstacleHeuristic(std::shared_ptr<Node3d> next_node);
    bool GetResult(HybridAStartResult* result);
    bool GetResultWithAircraft(HybridAStartResult* result);
    bool GetTemporalProfile(HybridAStartResult* result);
    bool GetTemporalProfileWithAircraft(HybridAStartResult* result);

private:
    size_t next_node_num_ = 0;
    double max_steer_angle_ = 0.0;
    double step_size_ = 0.0;
    double xy_grid_resolution_ = 0.0;
    double delta_t_ = 0.0;
    double traj_forward_penalty_ = 0.0;
    double traj_back_penalty_ = 0.0;
    double traj_gear_switch_penalty_ = 0.0;
    double traj_steer_penalty_ = 0.0;
    double traj_steer_change_penalty_ = 0.0;

    double wheel_base_ = 2.56;
    double front_edge_to_center_ = 3.89;
    double back_edge_to_center_ = 1.04;
    double left_edge_to_center_ = 1.055;
    double right_edge_to_center_ = 1.055;
    double length_ = 4.9;
    double width_ = 2.1;

    std::vector<double> XYbounds_;
    std::shared_ptr<Node3d> start_node_;
    std::shared_ptr<Node3d> end_node_;
    std::shared_ptr<Node3d> final_node_;
    std::vector<std::vector<common::math::LineSegment2d>>
        obstacles_linesegments_vec_;

    struct cmp
    {
        bool operator()(const std::pair<std::string, double>& left,
                        const std::pair<std::string, double>& right) const
        {
            return left.second > right.second;
        }
    };
    std::priority_queue<std::pair<std::string, double>,
                        std::vector<std::pair<std::string, double>>, cmp>
        open_pq_;
    std::unordered_map<std::string, std::shared_ptr<Node3d>> open_set_;
    std::unordered_map<std::string, std::shared_ptr<Node3d>> close_set_;
    std::unique_ptr<ReedShepp> reed_shepp_generator_;
    std::unique_ptr<GridSearch> grid_a_star_heuristic_generator_;
    HybridAStarConfig config_;
};
} // namespace open_space_plan_tools
} // namespace common
