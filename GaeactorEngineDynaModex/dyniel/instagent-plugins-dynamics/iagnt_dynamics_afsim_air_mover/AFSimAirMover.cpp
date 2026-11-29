#include "AFSimAirMover.h"

#define M_PI 3.141592653589793116

inline double radiansToDegrees(double radians) {
    double degrees = radians * (180.0 / M_PI);
    if(degrees < 0){
        degrees += 360;
    }
    return degrees;
}

inline bool IsFinite(double aValue)
{
    return aValue < 1.0E250;
}

AFSimAirMover::AFSimAirMover()
{
    m_path_build = false;
}

AFSimAirMover::~AFSimAirMover()
{
    m_path.Reset();
}

void AFSimAirMover::Update(double aSimTime)
{
    // double dt = aSimTime - get_last_update_time();
    if(aSimTime > m_segment_complete_time && !m_hitting_waypoint){
        m_hitting_waypoint = true;
        hit_waypoint(aSimTime);
        m_hitting_waypoint = false;
    } else {
        update_position(aSimTime);
    }
}

void AFSimAirMover::pause(double aSimTime, double aUnpauseTime)
{

}

void AFSimAirMover::unpause(double aSimTime, bool interrupt)
{

}

void AFSimAirMover::create_path()
{
    // 假设5个waypoint点
    {
        // WsfWaypoint new_waypoint0;
        // new_waypoint0.SetLon(119.92688921539047);
        // new_waypoint0.SetLat(23.770972212113207);
        // new_waypoint0.SetAlt(1500);

        // WsfWaypoint new_waypoint1;
        // new_waypoint1.SetLon(119.3520936868128);
        // new_waypoint1.SetLat(23.911893999009152);
        // new_waypoint1.SetAlt(1800);

        // WsfWaypoint new_waypoint2;
        // new_waypoint2.SetLon(119.1051883910335);
        // new_waypoint2.SetLat(23.243882459743517);
        // new_waypoint2.SetAlt(1800);

        // WsfWaypoint new_waypoint3;
        // new_waypoint3.SetLon(119.7096125551027);
        // new_waypoint3.SetLat(23.078622818559523);
        // new_waypoint3.SetAlt(1800);

        // WsfWaypoint new_waypoint4;
        // new_waypoint4.SetLon(119.92096348829006);
        // new_waypoint4.SetLat(23.722155951868103);
        // new_waypoint4.SetAlt(1800);

        // m_route.Append(new_waypoint0);
        // m_route.Append(new_waypoint1);
        // m_route.Append(new_waypoint2);
        // m_route.Append(new_waypoint3);
        // m_route.Append(new_waypoint4);
        // m_route.ProcessWaypoint()
    }
    // m_path.Build();
    m_path.Reset();
    WsfWaypoint& start = m_route[0];
    m_current_state.mAltitude = start.GetAlt();
    m_current_state.mLongitude = start.GetLon();
    m_current_state.mLatitude = start.GetLat();
    double heading = start.GetHeading();
    m_current_state.mOrientationNED[0] = heading;
    m_current_state.mOrientationNED[1] = 0;
    m_current_state.mOrientationNED[2] = 0;

    double speed = start.GetSpeed();
    if(speed < 1e-3){
        speed = 300;
    }
    m_current_state.mVelocityNED[0] = cos(heading) * speed;
    m_current_state.mVelocityNED[1] = sin(heading) * speed;
    m_current_state.mVelocityNED[2] = 0;
    m_path_start_time = 0;
    mTargetTypeFlags = 0;
    // m_platform_azimuth = 0;
    // m_platform_pitch = 0;
    // m_platform_roll = 0;
    m_target_index = 0;
    m_segment_complete_time = 1;
    m_hitting_waypoint = false;
    process_next_point(0);

    m_path_build = true;
}

void AFSimAirMover::update_position(double aSimTime)
{
    double last_update_time = GetLastUpdateTime();
    double time_change = aSimTime - last_update_time;
    if(time_change > 0)
    {
        double rel_time = aSimTime - m_path_start_time;
        if(rel_time <= m_path.GetDuration())
        {
            // WsfPathState state;
            m_path.GetState(rel_time, m_current_state);
            m_current_state.GetLocationLLA(m_platform_lat, m_platform_lon, m_platform_alt);
            m_platform_azimuth = radiansToDegrees(m_current_state.mOrientationNED[0]);
            m_platform_pitch   = radiansToDegrees(m_current_state.mOrientationNED[1]);
            m_platform_roll    = radiansToDegrees(m_current_state.mOrientationNED[2]);
        }
    }
}

void AFSimAirMover::step(int &i, double& lon, double& lat, double& alt, double& roll, double& pitch, double& azimuth)
{
    if(!m_path_build) return;
    std::lock_guard<std::mutex> lock(step_mutex_);
    Update(i * m_step_time);
    i++;

    lon     = m_platform_lon;
    lat     = m_platform_lat;
    alt     = m_platform_alt;
    roll    = m_platform_roll;
    pitch   = m_platform_pitch;
    azimuth = m_platform_azimuth;
}

void AFSimAirMover::hit_waypoint(double aSimTime)
{
    if ((get_target_index() < get_current_index()) && (fabs(aSimTime - m_path_start_time) < std::numeric_limits<double>::epsilon()))
    {
        // Pause the mover and issue a warning
        // Pause(aSimTime, UtMath::cDOUBLE_MAX);
        // auto out = ut::log::warning() << "Platform cannot execute route while movement is paused.";
        // out.AddNote() << "T = " << aSimTime;
        // out.AddNote() << "Platform: " << GetPlatform()->GetName();
    }
    else
    {
        // Reset the path and proceed to the next waypoint
        m_path_start_time = aSimTime;
        ResetPath(aSimTime);
        waypoint_reached(aSimTime);
    }
}

void AFSimAirMover::waypoint_reached(double aSimTime)
{
    process_next_point(aSimTime);
}

bool AFSimAirMover::process_next_point(double aSimTime)
{
    while (process_next_point_stage(aSimTime))
    {
    }
    return m_process_point_stage == -1;
}

bool AFSimAirMover::process_next_point_stage(double aSimTime)
{
    bool advanced   = true;
    int  startStage = m_process_point_stage;

    if (m_process_point_stage <= 0) // Switch target stage
    {
        // if (IsPaused())
        // {
        //     advanced = false;
        // }
        // else
        if (m_target_index < (int)m_route.GetSize())
        {
            int newTargetIndex = GetNextWaypointIndex(m_target_index);
            if (int(m_route.GetSize()) > newTargetIndex)
            {
                m_current_index = m_target_index;
                m_target_index  = newTargetIndex;
                // SetGuidanceFrom(m_route[m_current_index]);
                SetGuidanceTo(m_route[m_target_index]);
            }
            else
            {
                m_current_index = m_target_index;
                m_target_index  = newTargetIndex;
            }
            m_process_point_stage = 1;
        }
        else
        {
            // It's possible to have an invalid target index.
            // This prevents executing triggers on the last point more than once
            m_process_point_stage = 2;
        }
    }
    else if (m_process_point_stage == 1) // Triggers stage
    {
        ++m_process_point_stage;
        // 执行部分脚本
        // ExecuteTriggers(aSimTime, m_current_index);
    }
    else if (m_process_point_stage == 2) // Pause Stage
    {
        ++m_process_point_stage;
        WsfWaypoint& currentPoint = m_route[m_current_index];
        // if (currentPoint.GetPauseTime() > 0.0)
        // {
        //     // Waypoint contains a pause, wait until end of pause to execute remaining stages
        //     Pause(aSimTime, aSimTime + currentPoint.GetPauseTime());
        //     advanced = false;
        // }
    }
    else if (m_process_point_stage == 3) // Final stage, go to next waypoint or End of path.
    {
        m_process_point_stage        = -1;
        WsfWaypoint& currentPoint = m_route[m_current_index];
        if (int(m_route.GetSize()) > m_target_index)
        {
            DoAdvanceToNextWaypoint(aSimTime);
        }
        else
        {
            // 暂时不考虑结束的情况
            // ExecuteEndOfPath(aSimTime, currentPoint);
            // WsfObserver::MoverPathEnded(GetSimulation())(aSimTime, this);
        }
        advanced = false;
    }
    // If the state is changed by a callback, this prevents executing the remainder stages
    advanced = advanced && (m_process_point_stage > startStage);
    return advanced;
}

int AFSimAirMover::shift_mode(int mode, const std::vector<double> &params, bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);
    auto error = 0;

    switch (mode)
    {
    case NewHeading:
    {
        if(params.size() >= 4){
            WsfWaypoint waypoint;
            waypoint.SetLon(params[0]);
            waypoint.SetLat(params[1]);
            waypoint.SetAlt(params[2]);
            waypoint.SetSpeed(params[3]);
            m_route.Append(waypoint);
        } else {
            error = 1;
            break;
        }
        break;
    }
    case NewHeadings:
    {
        if(params.size() % 4 == 0){
            m_route.Clear();
            for(int i = 0, size = params.size(); i < size; i+=4){
                WsfWaypoint waypoint;
                waypoint.SetLon(params[i+0]);
                waypoint.SetLat(params[i+1]);
                waypoint.SetAlt(params[i+2]);
                if(params[i+3] > 0){
                    waypoint.SetSpeed(params[i+3]);
                }
                m_route.Append(waypoint);
            }
            create_path();
        } else {
            error = 2;
            break;
        }
        break;
    }
    case AttachedIdle:
    default:
    {
        // do something
        break;
    }
    }
    return error;
}

void AFSimAirMover::set_location0(double lon, double lat, double alt)
{
    m_platform_lon = lon;
    m_platform_lat = lat;
    m_platform_alt = alt;
}

int AFSimAirMover::GetNextWaypointIndex(int aPointIndex)
{
    const WsfWaypoint& targetPoint = m_route[aPointIndex];
    int                targetIndex = aPointIndex + 1;
    WsfStringId        gotoLabel   = targetPoint.GetGotoId();
    if (gotoLabel != 0)
    {
        int gotoIndex = m_route.GetWaypointIndexAt(gotoLabel);
        if (gotoIndex < int(m_route.GetSize()))
        {
            targetIndex = gotoIndex;
        }
    }
    return targetIndex;
}

void AFSimAirMover::DoAdvanceToNextWaypoint(double aSimTime)
{
    const WsfWaypoint& targetPoint    = m_route[m_target_index];
    unsigned int       nextPointIndex = GetNextWaypointIndex(m_target_index);
    const WsfWaypoint* nextPointPtr   = nullptr;
    if (nextPointIndex < m_route.GetSize())
    {
        nextPointPtr = &m_route[nextPointIndex];
    }
    AdvanceToNextWaypoint(aSimTime, targetPoint, nextPointPtr);
}

void AFSimAirMover::AdvanceToNextWaypoint(double aSimTime, const WsfWaypoint &aTarget, const WsfWaypoint *aNextPointPtr)
{
    if (aTarget.GetPointType() & WsfWaypoint::cHEADING_MASK)
    {
        UpdateConstraints(aTarget);
    }
    Update(aSimTime);
    ResetPath(aSimTime);
    CreatePath(aTarget, aNextPointPtr);
    ExecutePath(aSimTime);
}

void AFSimAirMover::UpdateConstraints(const WsfWaypoint &aWaypoint)
{
    if (aWaypoint.GetClimbRate() > 0.0)
    {
        mCurrentConstraints.mMaxClimbRate = std::min(mMoverConstraints.mMaxClimbRate, aWaypoint.GetClimbRate());
    }
    else if (aWaypoint.GetClimbRate() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxClimbRate = mDefaultClimbRate;
    }

    if (aWaypoint.GetMaximumFlightPathAngle() > 0.0)
    {
        mCurrentConstraints.mMaxFlightPathAngle =
            std::min(mMoverConstraints.mMaxFlightPathAngle, aWaypoint.GetMaximumFlightPathAngle());
    }
    else if (aWaypoint.GetMaximumFlightPathAngle() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxFlightPathAngle = mMoverConstraints.mMaxFlightPathAngle;
    }

    if (aWaypoint.GetLinearAccel() > 0.0)
    {
        mCurrentConstraints.mMaxLinearAccel = std::min(mMoverConstraints.mMaxLinearAccel, aWaypoint.GetLinearAccel());
    }
    else if (aWaypoint.GetLinearAccel() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxLinearAccel = mDefaultLinearAcceleration;
    }

    if (aWaypoint.GetRadialAccel() > 0.0)
    {
        mCurrentConstraints.mMaxRadialAccel = std::min(mMoverConstraints.mMaxRadialAccel, aWaypoint.GetRadialAccel());
    }
    else if (aWaypoint.GetRadialAccel() == WsfPath::cUSE_DEFAULT)
    {
        mCurrentConstraints.mMaxRadialAccel = mDefaultRadialAcceleration;
    }

    m_path_computer.GetConstraints() = mCurrentConstraints;
}

void AFSimAirMover::SetGuidanceTo(const WsfWaypoint &aTargetWaypoint)
{
    if (aTargetWaypoint.GetSpeed() != WsfPath::cDOUBLE_NOT_SET)
    {
        m_target.mSpeed = aTargetWaypoint.GetSpeed();
        m_target.mTargetType |= WsfPathTarget::cSPEED;
    }

    if (aTargetWaypoint.GetAlt() != WsfPath::cDOUBLE_NOT_SET)
    {
        m_target.mAltitude = aTargetWaypoint.GetAlt();
        m_target.mTargetType |= WsfPathTarget::cALTITUDE;
    }
}

void AFSimAirMover::ResetPath(double aSimTime)
{
    m_path.Reset();
}

void AFSimAirMover::CreatePath(const WsfWaypoint &aTargetPoint, const WsfWaypoint *aNextPointPtr)
{
    // mCurrentConstraints.mIsOnGround = mIsOnGround;
    // WsfPathState currentState;
    // currentState.mLongitude = m_platform_lon;
    // currentState.mLatitude = m_platform_lat;
    // currentState.mAltitude = m_platform_alt;
    m_path_computer.CreateTarget(m_current_state, mCurrentConstraints, mMoverConstraints, aTargetPoint, aNextPointPtr, m_target);

    CreatePath(false);

    // If the target point is a 'TIME_TO_POINT', revise the speed to reach the point at the desired time.
    // if ((aTargetPoint.GetPointType() & WsfWaypoint::cTIME_TO_POINT) && (aTargetPoint.GetDistanceOrTime() > 0.0))
    // {
    //     mPathComputer.RevisePathHitPointAtTime(mTarget, mPath);
    // }
}

void AFSimAirMover::CreatePath(bool aResetDefaults)
{
    m_path_computer.ConstrainTarget(m_target, mCurrentConstraints);
    m_target.mTargetType |= mTargetTypeFlags;
    m_path_computer.ComputePath(m_current_state, m_target, m_path);
}

void AFSimAirMover::ExecutePath(double aSimTime)
{
    {
        m_process_point_stage = -1;
    }

    m_path_start_time = aSimTime;
    if(IsFinite(m_path.GetDuration())){
        SetCompleteTime(aSimTime + m_path.GetDuration());
    }
}

void AFSimAirMover::SetCompleteTime(double aSimTime)
{
    if(IsFinite(aSimTime))
    {
        // todo
        m_segment_complete_time = aSimTime;
    }
}
