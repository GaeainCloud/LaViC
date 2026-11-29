#ifndef AFSIMAIRMOVERV3_H
#define AFSIMAIRMOVERV3_H

#include "AFSim/mover/AFSWaypointMover.h"

class AFSimAirMoverV3: public AFSWaypointMover
{
public:
    AFSimAirMoverV3();
    ~AFSimAirMoverV3();

    void create_path();
    void append_waypoint(double lon, double lat, double alt, double speed);
    bool route_empty();

    void step(int& i, double& lon, double& lat, double& alt, double& roll, double& pitch, double& azimuth);

    int shift_mode(int mode,
                   const std::vector<double> &params,
                   bool performImmediately);

private:
    const double m_step_time = 0.5;
    enum WorkingMode
    {
        E_GoToAltitude = 1,
        E_GoToSpeed = 2,
        E_TurnToHeading = 3,
        E_NewHeading = 20,
        E_NewHeadings = 21,
        E_AttachedIdle = 999
    };
    bool m_path_build;

    std::mutex shift_mode_mutex_;
    std::mutex step_mutex_;

    double m_current_simtime;
};

#endif // AFSIMAIRMOVERV3_H
