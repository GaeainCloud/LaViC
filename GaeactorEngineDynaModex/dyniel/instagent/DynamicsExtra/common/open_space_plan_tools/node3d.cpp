#include "node3d.h"
#include <cmath>
#include <iostream>
#include "../common_util/check_macros.h"
#include "../common_util/log.h"
#include "../common_util/param.h"
#include "vec2d.h"

namespace common {
namespace open_space_plan_tools {
using common::math::Box2d;

Node3d::Node3d(double x, double y, double phi)
{
    x_ = x;
    y_ = y;
    phi_ = phi;
}

Node3d::Node3d(double x, double y, double phi,
               const std::vector<double>& XYbounds,
               const HybridAStarConfig& config)
{
    if (XYbounds.size() != 4U)
    {
        std::cout << "XYbounds size is not 4, but" << XYbounds.size();
        return;
    }

    x_ = x;
    y_ = y;
    phi_ = phi;

    x_grid_ = static_cast<int>((x_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid_ = static_cast<int>((y_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid_ = static_cast<int>((phi_ - (-PI)) / config.phi_grid_resolution);

    traversed_x_.push_back(x);
    traversed_y_.push_back(y);
    traversed_phi_.push_back(phi);

    index_ = ComputeStringIndex(x_grid_, y_grid_, phi_grid_, phi1_);
}

Node3d::Node3d(const std::vector<double>& traversed_x,
               const std::vector<double>& traversed_y,
               const std::vector<double>& traversed_phi,
               const std::vector<double>& XYbounds,
               const HybridAStarConfig& config)
{
    CHECK_EQ(XYbounds.size(), 4U);
    CHECK_EQ(traversed_x.size(), traversed_phi.size());

    x_ = traversed_x.back();
    y_ = traversed_y.back();
    phi_ = traversed_phi.back();

    // XYbounds in xmin, xmax, ymin, ymax
    x_grid_ = static_cast<int>((x_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid_ = static_cast<int>((y_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid_ = static_cast<int>((phi_ - (-PI)) / config.phi_grid_resolution);

    traversed_x_ = traversed_x;
    traversed_y_ = traversed_y;
    traversed_phi_ = traversed_phi;

    index_ = ComputeStringIndex(x_grid_, y_grid_, phi_grid_);
    step_size_ = traversed_x.size();
}

Node3d::Node3d(double x, double y, double phi, double phi1)
{
    x_ = x;
    y_ = y;
    phi_ = phi;
    phi1_ = phi1;
}

Node3d::Node3d(double x, double y, double phi, double phi1,
               const std::vector<double>& XYbounds,
               const HybridAStarConfig& config)
{
    if (XYbounds.size() != 4U)
    {
        std::cout << "XYbounds size is not 4, but" << XYbounds.size();
        return;
    }

    x_ = x;
    y_ = y;
    phi_ = phi;

    double L = config.tractor_param_config.wheel_base;
    double L1 = config.aircraft_param_config.wheel_base;

    phi1_ = phi1;
    x1_ = x_ + std::cos(phi_) * L + std::cos(phi1_) * L1;
    y1_ = y_ + std::sin(phi_) * L + std::sin(phi1_) * L1;

    x_grid_ = static_cast<int>((x_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid_ = static_cast<int>((y_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid_ = static_cast<int>((phi_ - (-PI)) / config.phi_grid_resolution);

    x_grid1_ =
        static_cast<int>((x1_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid1_ =
        static_cast<int>((y1_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid1_ = static_cast<int>((phi1_ - (-PI)) / config.phi_grid_resolution);

    // DEBUG_LOG << "node x:" << x;
    // DEBUG_LOG << "node y:" << y;
    // DEBUG_LOG << "node phi:" << phi;
    // DEBUG_LOG << "node x1:" << x1_;
    // DEBUG_LOG << "node y1:" << y1_;
    // DEBUG_LOG << "node phi1:" << phi1_;

    traversed_x_.push_back(x);
    traversed_y_.push_back(y);
    traversed_phi_.push_back(phi);
    traversed_x1_.push_back(x1_);
    traversed_y1_.push_back(y1_);
    traversed_phi1_.push_back(phi1);

    index_ = ComputeStringIndex(x_grid_, y_grid_, phi_grid_, phi_grid1_);
}

Node3d::Node3d(const std::vector<double>& traversed_x,
               const std::vector<double>& traversed_y,
               const std::vector<double>& traversed_phi,
               const std::vector<double>& traversed_x1,
               const std::vector<double>& traversed_y1,
               const std::vector<double>& traversed_phi1,
               const std::vector<double>& XYbounds,
               const HybridAStarConfig& config)
{

    CHECK_EQ(XYbounds.size(), 4U);
    CHECK_EQ(traversed_x.size(), traversed_phi.size());

    x_ = traversed_x.back();
    y_ = traversed_y.back();
    phi_ = traversed_phi.back();

    x1_ = traversed_x1.back();
    y1_ = traversed_y1.back();
    phi1_ = traversed_phi1.back();

    // XYbounds in xmin, xmax, ymin, ymax
    x_grid_ = static_cast<int>((x_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid_ = static_cast<int>((y_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid_ = static_cast<int>((phi_ - (-PI)) / config.phi_grid_resolution);

    x_grid1_ =
        static_cast<int>((x1_ - XYbounds[0]) / config.xy_grid_resolution);
    y_grid1_ =
        static_cast<int>((y1_ - XYbounds[2]) / config.xy_grid_resolution);
    phi_grid1_ = static_cast<int>((phi1_ - (-PI)) / config.phi_grid_resolution);

    traversed_x_ = traversed_x;
    traversed_y_ = traversed_y;
    traversed_phi_ = traversed_phi;

    traversed_x1_ = traversed_x1;
    traversed_y1_ = traversed_y1;
    traversed_phi1_ = traversed_phi1;

    index_ = ComputeStringIndex(x_grid_, y_grid_, phi_grid_, phi_grid1_);
    step_size_ = traversed_x.size();
}

Box2d Node3d::GetBoundingBox(TractorParamConfig& tractorParam, const double x,
                             const double y, const double phi)
{
    double ego_length = tractorParam.length + tractorParam.safe_buff;
    double ego_width = tractorParam.width + tractorParam.safe_buff;
    double shift_distance = ego_length / 2.0 - tractorParam.back_edge_to_center;
    Box2d ego_box({x + shift_distance * std::cos(phi),
                   y + shift_distance * std::sin(phi)},
                  phi, ego_length, ego_width);
    return ego_box;
}
std::vector<math::LineSegment2d>
Node3d::GetAircraftPolygon(AircraftParamConfig& aircParam, const double x,
                           const double y, const double phi)
{

    Point p1 = {0, aircParam.width / 2.0};
    Point p2 = {0, -aircParam.width / 2.0};
    Point p3 = {-aircParam.length, 0};

    std::vector<Point> polygon1 = {p1, p2, p3};
    std::vector<math::LineSegment2d> polygon_lines;
    math::Vec2d point1, point2, point3;
    std::vector<double> x_vals1, y_vals1;

    for (auto& p : polygon1)
    {
        double nx = p.x;
        double ny = p.y;
        double new_x = nx * std::cos(phi) - ny * std::sin(phi);
        double new_y = nx * std::sin(phi) + ny * std::cos(phi);
        x_vals1.emplace_back(new_x + x);
        y_vals1.emplace_back(new_y + y);
    }
    point1.set_x(x_vals1[0]);
    point1.set_y(y_vals1[0]);
    point2.set_x(x_vals1[1]);
    point2.set_y(y_vals1[1]);
    point3.set_x(x_vals1[2]);
    point3.set_y(y_vals1[2]);

    polygon_lines.emplace_back(point1, point2);
    polygon_lines.emplace_back(point2, point3);
    polygon_lines.emplace_back(point3, point1);

    return polygon_lines;
}

bool Node3d::operator==(const Node3d& right) const
{
    return right.GetIndex() == index_;
}

std::string Node3d::ComputeStringIndex(int x_grid, int y_grid, int phi_grid)
{
    return std::to_string(x_grid) + "_" + std::to_string(y_grid) + "_"
           + std::to_string(phi_grid);
}
std::string Node3d::ComputeStringIndex(int x_grid, int y_grid, int phi_grid,
                                       int phi_grid1)
{
    return std::to_string(x_grid) + "_" + std::to_string(y_grid) + "_"
           + std::to_string(phi_grid) + "_" + std::to_string(phi_grid1);
}
} // namespace open_space_plan_tools
} // namespace common
