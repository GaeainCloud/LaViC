#ifndef AFSIMAIRMOVER_H
#define AFSIMAIRMOVER_H

#include <QObject>
#include <mutex>
#include "AFSim/mover/AFSMoverBase.h"
#include "WsfPathList.hpp"
#include "WsfRoute.hpp"
#include "WsfPathComputer.hpp"

class AFSimAirMover: public AFSMoverBase
{
    // Q_OBJECT
public:
    explicit AFSimAirMover();
    ~AFSimAirMover();

    void Update(double aSimTime) override;
    void pause(double aSimTime, double aUnpauseTime) override;
    void unpause(double aSimTime, bool interrupt) override;

    void create_path();

    void update_position(double aSimTime);

    void step(int& i, double& lon, double& lat, double& alt, double& roll, double& pitch, double& azimuth);
    void hit_waypoint(double aSimTime);
    void waypoint_reached(double aSimTime);

    bool process_next_point(double aSimTime);
    bool process_next_point_stage(double aSimTime);

    int get_target_index() const {return m_target_index;}
    int get_current_index() const {return m_current_index;}

    int shift_mode(int mode,
                   const std::vector<double> &params,
                   bool performImmediately);

    void set_location0(double lon, double lat, double alt);

    WsfRoute* get_route() {return &m_route;}
// signals:

private:
    int GetNextWaypointIndex(int aPointIndex);
    void DoAdvanceToNextWaypoint(double aSimTime);
    void AdvanceToNextWaypoint(double aSimTime, const WsfWaypoint& aTarget, const WsfWaypoint* aNextPointPtr);

    void UpdateConstraints(const WsfWaypoint& aWaypoint);
    // void SetGuidanceFrom(const WsfWaypoint& aPreviousWaypoint);
    void SetGuidanceTo(const WsfWaypoint& aNextWaypoint);

    void ResetPath(double aSimTime);
    void CreatePath(const WsfWaypoint& aTargetPoint, const WsfWaypoint* aNextPointPtr = nullptr);
    void CreatePath(bool aResetDefaults = true);
    void ExecutePath(double aSimTime);

    void SetCompleteTime(double aSimTime);

private:
    WsfPathList m_path;
    WsfPathTarget m_target;
    WsfPathComputer m_path_computer;
    WsfRoute m_route;
    WsfPathState m_current_state;

    WsfPathConstraints mMoverConstraints;
    //! Currently used constraints
    WsfPathConstraints mCurrentConstraints;
    double mDefaultRadialAcceleration;
    double mDefaultLinearAcceleration;
    double mDefaultClimbRate;

    unsigned int mTargetTypeFlags;

    bool m_updating;
    int m_process_point_stage;
    int m_target_index;
    int m_current_index;

    double m_path_start_time;
    bool m_hitting_waypoint;

    const double m_step_time = 0.5;

    double m_segment_complete_time;
// public:
    double m_platform_lon;
    double m_platform_lat;
    double m_platform_alt;

    double m_platform_roll;
    double m_platform_pitch;
    double m_platform_azimuth;

    bool m_path_build;

    enum WorkingMode
    {
        NewHeading = 20,
        NewHeadings = 21,
        AttachedIdle = 999
    };

    std::mutex shift_mode_mutex_;
    std::mutex step_mutex_;
};

#endif // AFSIMAIRMOVER_H
