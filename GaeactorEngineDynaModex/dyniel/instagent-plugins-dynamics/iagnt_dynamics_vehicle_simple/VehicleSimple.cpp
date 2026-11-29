#include "VehicleSimple.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

inline double calculateBearing(double x1, double y1, double x2, double y2) {
    double dx = x2 - x1;
    double dy = y2 - y1;

    double angle_rad = std::atan2(dy, dx);
    double bearing_rad = M_PI / 2 - angle_rad;
    double bearing_deg = bearing_rad * 180.0 / M_PI;
    if (bearing_deg < 0) {
        bearing_deg += 360.0;
    }

    return bearing_deg;
}

VehicleSimple::VehicleSimple()
{}

void VehicleSimple::append_vehicle_waypoint(double x, double y)
{
    m_route.push_back(std::make_pair(x, y));
}

void VehicleSimple::init_vehicle(double max_acc, double drag)
{
    m_running = false;
    m_cur_x = 0;
    m_cur_y = 0;
    m_cur_yaw = 0;
    m_cur_vx = 0;
    m_cur_vy = 0;
    m_max_acceleration = max_acc;
    m_drag_coefficient = drag;
    m_current_target_index = 0;
    m_throttle = 0.7;
    m_closed_route = false;
}

void VehicleSimple::step(double dt,
              double &x,
              double &y,
              double &yaw)
{
    std::lock_guard<std::mutex> lock(step_mutex_);

    if(!m_running) {
        x = m_cur_x;
        y = m_cur_y;
        yaw = m_cur_yaw;
        return;
    }

    if(m_route.size() == m_current_target_index){
        if(m_closed_route){
            m_current_target_index = 0;
        } else {
            // 逆序执行
            std::reverse(m_route.begin(), m_route.end());
            // m_route = std::vector<std::pair<double, double>>(m_route.rbegin(), m_route.rend());
            m_current_target_index = 0;
        }
    }
    // get target_waypoint
    auto wp = m_route[m_current_target_index];
    double dx = wp.first - m_cur_x;
    double dy = wp.second - m_cur_y;
    double distance = std::hypot(dx, dy);

    if(distance < 49){
        if(++m_current_target_index >= m_route.size()){
            return;
        }

        auto target = m_route[m_current_target_index];
        dx = target.first - m_cur_x;
        dy = target.second - m_cur_y;
        distance = std::hypot(dx, dy);
    }

    double dir_x = dx/distance;
    double dir_y = dy/distance;

    m_throttle = std::clamp(m_throttle, 0.0, 1.0);

    double throttle = m_throttle;
    if(distance < 64){
        throttle = m_throttle * 0.3;
    }

    double acc_magnitude = throttle * m_max_acceleration;
    double ax = dir_x * acc_magnitude;
    double ay = dir_y * acc_magnitude;

    ax -= m_drag_coefficient * m_cur_vx;
    ay -= m_drag_coefficient * m_cur_vy;

    m_cur_vx += ax * dt;
    m_cur_vy += ay * dt;

    m_cur_x += m_cur_vx * dt;
    m_cur_y += m_cur_vy * dt;

    auto speed = get_speed();
    if(speed > 0.01){
        m_cur_yaw = std::atan2(m_cur_vx, m_cur_vy);
    }

    x = m_cur_x;
    y = m_cur_y;
    yaw = m_cur_yaw;
}

double VehicleSimple::get_speed()
{
    return std::hypot(m_cur_vx, m_cur_vy);
}

int VehicleSimple::getMode() const
{
    return mode_;
}

void VehicleSimple::setMode(int mode)
{
    this->mode_ = mode;
}

int VehicleSimple::shiftMode(int mode, const std::vector<double> &params, bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);

    auto error = 0;

    switch (mode)
    {
    case VehicleStart:
    {
        // bool ok = false;
        // auto mc = m_linearmission_manager->major_course(ok);
        // if(ok && mc->waypoint_size() != 0)
        if(m_route.size() > 1 && !m_running)
        {
            m_running = true;
            auto p0 = m_route[0];
            auto p1 = m_route[1];
            auto bearing = calculateBearing(p0.first, p0.second,
                                            p1.first, p1.second);
            m_cur_yaw = bearing;
            check_closed_route();
        }
        break;
    }
    case VehicleStop:
    {
        m_running = false;
        m_cur_vx = 0;
        m_cur_vy = 0;
        break;
    }
    case VehicleShiftRoute:
    {
        // todo shift route
        if(params.size() % 2 == 0){
            m_running = false;
            m_route.clear();
            for(int i = 0, si = params.size(); i < si; i+=2){
                append_vehicle_waypoint(params[i], params[i+1]);
            }
            // m_cur_vx = 0;
            // m_cur_vy = 0;
            m_current_target_index = 0;

            check_closed_route();
            m_running = true;
        }
        break;
    }
    case VehicleAcc:
    {
        if(params.size() > 0){
            m_max_acceleration = params[0];
        }
        break;
    }
    case VehicleThrottle:
    {
        if(params.size() > 0){
            m_throttle = params[0];
        }
        break;
    }
    }

    return error;
}

void VehicleSimple::check_closed_route()
{
    const double threshold = 2;
    if(m_route.size() > 2){
        auto p0 = m_route.front();
        auto p1 = m_route.back();
        auto dx = p1.first - p0.first;
        auto dy = p1.second - p0.second;
        auto squared_distance = dx*dx + dy*dy;
        m_closed_route = squared_distance <= (threshold * threshold);
    }
}
