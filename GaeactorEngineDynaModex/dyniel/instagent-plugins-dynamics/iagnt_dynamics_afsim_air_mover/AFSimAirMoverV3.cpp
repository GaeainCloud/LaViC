#include "AFSimAirMoverV3.h"


inline double radiansToDegrees(double radians) {
#define M_PI 3.141592653589793116

    double degrees = radians * (180.0 / M_PI);
    if(degrees < 0){
        degrees += 360;
    }
    return degrees;
}

AFSimAirMoverV3::AFSimAirMoverV3() {
    m_path_build = false;
}

AFSimAirMoverV3::~AFSimAirMoverV3()
{
    // ResetPath(0);
}

void AFSimAirMoverV3::create_path()
{
    // GetRoute()->Append()
    ResetPath(0);
    WsfWaypoint& start = GetRoute()->GetWaypointAt(0);
    SetCurrentState(start.GetLon(), start.GetLat(), start.GetAlt());
    SetCurrentOrientationNED(start.GetHeading(), 0, 0);
    double heading = start.GetHeading();
    double velNED[3];
    double speed = start.GetSpeed();
    if(speed < 1e-3){
        speed = 300;
    }
    velNED[0] = cos(heading) * speed;
    velNED[1] = sin(heading) * speed;
    velNED[2] = 0;
    SetCurrentVelocityNED(velNED);
    ProcessNextPoint(0);
    m_path_build = true;
}

void AFSimAirMoverV3::append_waypoint(double lon, double lat, double alt, double speed)
{
    WsfWaypoint wp;
    wp.SetLon(lon);
    wp.SetLat(lat);
    wp.SetAlt(alt);
    wp.SetSpeed(speed);
    GetRoute()->Append(wp);
}

bool AFSimAirMoverV3::route_empty()
{
    return GetRoute()->Empty();
}

void AFSimAirMoverV3::step(int &i, double &lon, double &lat, double &alt, double &roll, double &pitch, double &azimuth)
{
    if(!m_path_build) return;
    std::lock_guard<std::mutex> lock(step_mutex_);
    if(i == 37){
        i = 37;
    }
    Update(i * m_step_time);
    m_current_simtime = i * m_step_time;
    i++;

    GetCurrentState(lon, lat, alt);
    double y, p, r;
    GetCurrentOrientationNED(y, p, r);
    azimuth = radiansToDegrees(y);
    pitch = radiansToDegrees(p);
    roll = radiansToDegrees(r);
}

int AFSimAirMoverV3::shift_mode(int mode, const std::vector<double> &params, bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);
    auto error = 0;

    switch (mode)
    {
    case E_GoToAltitude:
    {
        if(params.size() >= 3){
            bool keeproute = (int)params[2] == 0? false: true;
            this->GoToAltitude(m_current_simtime, params[0], params[1], keeproute);
        } else {
            error = 1;
        }
        break;
    }
    case E_GoToSpeed:
    {
        if(params.size() >= 3){
            bool keeproute = (int)params[2] == 0? false: true;
            this->GoToSpeed(m_current_simtime, params[0], params[1], keeproute);
        } else {
            error = 1;
        }
        break;
    }
    case E_TurnToHeading:
    {
        if(params.size() >= 3){
            int direction = (int)params[2];
            WsfPath::TurnDirection tdirection;
            if(direction == -1){
                tdirection = WsfPath::cTURN_DIR_LEFT;
            } else if(direction == 1){
                tdirection = WsfPath::cTURN_DIR_RIGHT;
            } else {
                tdirection = WsfPath::cTURN_DIR_SHORTEST;
            }
            this->TurnToHeading(m_current_simtime, params[0], params[1], tdirection);
        } else {
            error = 1;
        }
        break;
    }
    case E_NewHeading:
    {
        if(params.size() >= 4){
            WsfWaypoint waypoint;
            waypoint.SetLon(params[0]);
            waypoint.SetLat(params[1]);
            waypoint.SetAlt(params[2]);
            waypoint.SetSpeed(params[3]);
            GetRoute()->Append(waypoint);
        } else {
            error = 1;
            break;
        }
        break;
    }
    case E_NewHeadings:
    {
        if(params.size() % 4 == 0){
            GetRoute()->Clear();
            for(int i = 0, size = params.size(); i < size; i+=4){
                WsfWaypoint waypoint;
                waypoint.SetLon(params[i+0]);
                waypoint.SetLat(params[i+1]);
                waypoint.SetAlt(params[i+2]);
                if(params[i+3] > 0){
                    waypoint.SetSpeed(params[i+3]);
                }
                GetRoute()->Append(waypoint);
            }
            create_path();
        } else {
            error = 2;
            break;
        }
        break;
    }
    case E_AttachedIdle:
    default:
    {
        // do something
        break;
    }
    }
    return error;
}
