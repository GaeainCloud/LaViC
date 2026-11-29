#pragma once
#include "../common_util/log.h"

#include <memory>
#include <string>
#include <vector>
#include "../math/box2d.h"
#include "../common_util/param.h"
#include "instagent_export_globals.h"

namespace common {
namespace open_space_plan_tools {
class INSTAGENT_EXPORT Node3d
{
public:
    Node3d(const double x, const double y, const double phi);
    Node3d(const double x, const double y, const double phi,
           const std::vector<double>& XYbounds,
           const HybridAStarConfig& config);
    Node3d(const std::vector<double>& traversed_x,
           const std::vector<double>& traversed_y,
           const std::vector<double>& traversed_phi,
           const std::vector<double>& XYbounds,
           const HybridAStarConfig& config);
    Node3d(const double x, const double y, const double phi, const double phi1);
    Node3d(const double x, const double y, const double phi, const double phi1,
           const std::vector<double>& XYbounds,
           const HybridAStarConfig& config);
    Node3d(const std::vector<double>& traversed_x,
           const std::vector<double>& traversed_y,
           const std::vector<double>& traversed_phi,
           const std::vector<double>& traversed_x1,
           const std::vector<double>& traversed_y1,
           const std::vector<double>& traversed_phi1,
           const std::vector<double>& XYbounds,
           const HybridAStarConfig& config);
    virtual ~Node3d() = default;
    static common::math::Box2d GetBoundingBox(TractorParamConfig& tractorParam,
                                              const double x, const double y,
                                              const double phi);
    static std::vector<math::LineSegment2d>
    GetAircraftPolygon(AircraftParamConfig& aircParam, const double x,
                       const double y, const double phi);
    double GetCost() const
    {
        return traj_cost_ + heuristic_cost_;
    }
    double GetTrajCost() const
    {
        return traj_cost_;
    }
    double GetHeuCost() const
    {
        return heuristic_cost_;
    }
    int GetGridX() const
    {
        return x_grid_;
    }
    int GetGridY() const
    {
        return y_grid_;
    }
    int GetGridPhi() const
    {
        return phi_grid_;
    }
    int GetGridX1() const
    {
        return x_grid1_;
    }
    int GetGridY1() const
    {
        return y_grid1_;
    }
    int GetGridPhi1() const
    {
        return phi_grid1_;
    }
    double GetX() const
    {
        return x_;
    }
    double GetY() const
    {
        return y_;
    }
    double GetPhi() const
    {
        return phi_;
    }
    double GetX1() const
    {
        return x1_;
    }
    double GetY1() const
    {
        return y1_;
    }
    double GetPhi1() const
    {
        return phi1_;
    }
    bool operator==(const Node3d& right) const;
    const std::string& GetIndex() const
    {
        return index_;
    }
    size_t GetStepSize() const
    {
        return step_size_;
    }
    bool GetDirec() const
    {
        return direction_;
    }
    double GetSteer() const
    {
        return steering_;
    }
    std::shared_ptr<Node3d> GetPreNode() const
    {
        return pre_node_;
    }
    const std::vector<double>& GetXs() const
    {
        return traversed_x_;
    }
    const std::vector<double>& GetYs() const
    {
        return traversed_y_;
    }
    const std::vector<double>& GetPhis() const
    {
        return traversed_phi_;
    }
    const std::vector<double>& GetXs1() const
    {
        return traversed_x1_;
    }
    const std::vector<double>& GetYs1() const
    {
        return traversed_y1_;
    }
    const std::vector<double>& GetPhis1() const
    {
        return traversed_phi1_;
    }
    void SetPre(std::shared_ptr<Node3d> pre_node)
    {
        pre_node_ = pre_node;
    }
    void SetDirec(bool direction)
    {
        direction_ = direction;
    }
    void SetTrajCost(double cost)
    {
        traj_cost_ = cost;
    }
    void SetHeuCost(double cost)
    {
        heuristic_cost_ = cost;
    }
    void SetSteer(double steering)
    {
        steering_ = steering;
    }
    std::string DebugString()
    {
        return "x:" + std::to_string(x_) + ", y:" + std::to_string(y_)
               + ", phi:" + std::to_string(phi_) + ", x1:" + std::to_string(x1_)
               + ", y1:" + std::to_string(y1_)
               + ", phi1:" + std::to_string(phi1_);
    }

private:
    static std::string ComputeStringIndex(int x_grid, int y_grid, int phi_grid);
    static std::string ComputeStringIndex(int x_grid, int y_grid, int phi_grid,
                                          int phi_grid1);

private:
    double x_ = 0.0;
    double y_ = 0.0;
    double phi_ = 0.0;
    double x1_ = 0.0;
    double y1_ = 0.0;
    double phi1_ = 0.0;
    size_t step_size_ = 1;
    std::vector<double> traversed_x_;
    std::vector<double> traversed_y_;
    std::vector<double> traversed_phi_;
    std::vector<double> traversed_x1_;
    std::vector<double> traversed_y1_;
    std::vector<double> traversed_phi1_;
    int x_grid_ = 0;
    int y_grid_ = 0;
    int phi_grid_ = 0;
    int x_grid1_ = 0;
    int y_grid1_ = 0;
    int phi_grid1_ = 0;
    std::string index_;
    double traj_cost_ = 0.0;
    double heuristic_cost_ = 0.0;
    double cost_ = 0.0;
    std::shared_ptr<Node3d> pre_node_ = nullptr;
    double steering_ = 0.0;
    // true for moving forward and false for moving backward
    bool direction_ = true;
};
} // namespace open_space_plan_tools
} // namespace common
