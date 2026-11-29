#ifndef VEHICLESIMPLE_H
#define VEHICLESIMPLE_H

#include <QJsonArray>
#include <mutex>

namespace iagnt {
class LinearMissionManager;
}

class VehicleSimple
{
public:
    VehicleSimple();
    void append_vehicle_waypoint(double x, double y);

    void init_vehicle(double max_acc, double drag);

    void step(double dt,
              double &x,
              double &y,
              double &yaw);

    double get_speed();

    int getMode() const;
    void setMode(int mode);

    int shiftMode(int mode,
                  const std::vector<double> &params,
                  bool performImmediately);

private:
    void check_closed_route();

private:
    enum WorkingMode
    {
        VehicleStart = 0,
        VehicleStop = 1,
        VehicleShiftRoute = 2,
        VehicleThrottle = 3,
        VehicleAcc = 20,
        AttachedIdle = 999
    };

    /**
     * @brief mode
     *
     * 0 - EjectTakeOff
     * 1 - ReturnCarrier
     * 2 - Hovering
     * 3 - Resume
     * 20 - NewHeading
     * 21 - NewHeadings
     * 22 - PolygonHeadings
     * 31 - ChangePlatformParams
     * 999 - AttachedIdle
     */
    int mode_ = AttachedIdle;

    bool m_running;
    double m_cur_x, m_cur_y;
    double m_cur_yaw;
    double m_cur_vx, m_cur_vy;
    double m_max_acceleration;
    double m_drag_coefficient;

    double m_throttle;

    size_t m_current_target_index;

    bool m_closed_route;

    std::vector<std::pair<double, double>> m_route;

private:
    std::mutex shift_mode_mutex_;
    std::mutex step_mutex_;
};

#endif // VEHICLESIMPLE_H
