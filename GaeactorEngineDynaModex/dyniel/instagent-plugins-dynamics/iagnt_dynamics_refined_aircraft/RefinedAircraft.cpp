#include "RefinedAircraft.h"
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

RefinedAircraft::RefinedAircraft()
{
    // Initialize default state
    current_state_ = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
}

RefinedAircraft::~RefinedAircraft()
{
}

void RefinedAircraft::init(double lat0, double lon0, double alt0, double speed0, double heading0)
{
    std::lock_guard<std::mutex> lock(mutex_);
    current_state_.lat = lat0;
    current_state_.lon = lon0;
    current_state_.alt = alt0;
    current_state_.speed = speed0;
    current_state_.yaw = Tools::deg2rad(heading0);
    current_state_.roll = 0.0;
    current_state_.pitch = 0.0;
}

void RefinedAircraft::init_constraints(double max_speed, double min_speed, double max_roll_rate, double max_pitch_rate, double max_yaw_rate, double max_accel)
{
    max_speed_ = max_speed;
    min_speed_ = min_speed;
    max_roll_rate_ = max_roll_rate * 3.14159 / 180.0;
    max_pitch_rate_ = max_pitch_rate * 3.14159 / 180.0;
    max_yaw_rate_ = max_yaw_rate * 3.14159 / 180.0;
    max_accel_ = max_accel;
}

void RefinedAircraft::setMode(int mode)
{
    std::lock_guard<std::mutex> lock(mutex_);
    mode_ = mode;
}

int RefinedAircraft::getMode() const
{
    return mode_;
}

void RefinedAircraft::shift_mode(int mode,
                                const std::vector<double> &params,
                                bool performImmediately)
{
    // std::lock_guard<std::mutex> lock(mutex_);
    switch (mode)
    {
    case ManualControl:
    {
        double heading, altitude, speed;
        heading = manual_target_.heading;
        altitude = manual_target_.altitude;
        speed = manual_target_.speed;
        if(params.size() >= 3)
        {
            heading = -params[0];
            altitude = params[1];
            speed = params[2];
        } else if(params.size() >= 2)
        {
            heading = -params[0];
            altitude = params[1];
        } else if(params.size() >= 1)
        {
            heading = -params[0];
        }
        setManualTargets(heading, altitude, speed);
        setMode(WorkingMode::ManualControl);
    }
        break;
    case AutomaticNavigation:
    {
        if(performImmediately){
            clearWaypoints();
        }
        if(params.size() % 4 != 0){
            std::cerr << "Error: Invalid number of parameters for AutomaticNavigation mode" << std::endl;
            return;
        }
        for(size_t i = 0; i < params.size(); i += 4){
            addWaypoint(params[i], params[i+1], params[i+2], params[i+3]);
        }
        setMode(WorkingMode::AutomaticNavigation);
    }
        break;
    
    case ManualControlHeading:
    {
        double heading;
        heading = manual_target_.heading;
        if(params.size() >= 1)
        {
            heading = -params[0];
        }
        updateManualTarget("heading", heading);
        setMode(WorkingMode::ManualControl);
    }
        break;
    case ManualControlAltitude:
    {
        double altitude;
        altitude = manual_target_.altitude;
        if(params.size() >= 1)
        {
            altitude = params[0];
        }
        updateManualTarget("altitude", altitude);
        setMode(WorkingMode::ManualControl);
    }
        break;
    case ManualControlSpeed:
    {
        double speed;
        speed = manual_target_.speed;
        if(params.size() >= 1)
        {
            speed = params[0];
        }
        updateManualTarget("speed", speed);
        setMode(WorkingMode::ManualControl);
    }
        break;
    default:
        std::cerr << "Error: Invalid mode for shift_mode" << std::endl;
        setMode(WorkingMode::Idle);
        return;
    }
}



void RefinedAircraft::setManualTargets(double heading, double altitude, double speed)
{
    std::lock_guard<std::mutex> lock(mutex_);
    manual_target_.heading = heading;
    manual_target_.altitude = altitude;
    manual_target_.speed = speed;
}

void RefinedAircraft::updateManualTarget(const std::string& param, double value)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (param == "heading") {
        manual_target_.heading = value;
    } else if (param == "altitude") {
        manual_target_.altitude = value;
    } else if (param == "speed") {
        manual_target_.speed = value;
    }
}

void RefinedAircraft::clearWaypoints()
{
    std::lock_guard<std::mutex> lock(mutex_);
    waypoints_.clear();
}

void RefinedAircraft::addWaypoint(double lon, double lat, double alt, double speed)
{
    std::lock_guard<std::mutex> lock(mutex_);
    waypoints_.push_back({lat, lon, alt, speed});
}

double RefinedAircraft::getSpeed() const
{
    return current_state_.speed;
}

void RefinedAircraft::step(double dt,
                           double &lon,
                           double &lat,
                           double &hgt,
                           int &ref,
                           double &roll,
                           double &pitch,
                           double &yaw,
                           double &azimuth)
{
    std::lock_guard<std::mutex> lock(mutex_);

    if (mode_ == ManualControl)
    {
        updateManual(dt);
    }
    else if (mode_ == AutomaticNavigation)
    {
        updateAutomatic(dt);
    }

    // Update position based on current velocity vector
    moveLocation(dt);

    // Output
    lon = current_state_.lon;
    lat = current_state_.lat;
    hgt = current_state_.alt;
    ref = 0; // WGS84 or similar reference
    roll = Tools::rad2deg(current_state_.roll);
    pitch = Tools::rad2deg(current_state_.pitch);
    yaw = Tools::rad2deg(current_state_.yaw);
    
    // Invert yaw for display to match User's CW expectation (since we inverted input)
    // yaw = -yaw;

    // Ensure 0-360 range
    while (yaw < 0.0) yaw += 360.0;
    while (yaw >= 360.0) yaw -= 360.0;
    
    azimuth = yaw;
}

void RefinedAircraft::updateManual(double dt)
{
    // Heading Hold -> Roll Control
    // Note: Internal dynamics seem to be CCW or inverted relative to user expectation (CW).
    // User expects 0=N, 90=E. If system treats +Angle as Left/West, we must negate user input.
    double target_yaw_rad = Tools::deg2rad(-manual_target_.heading);
    double yaw_err = target_yaw_rad - current_state_.yaw;
    yaw_err = Tools::normalizeAngle(yaw_err); // -pi to pi

    double speed_safe = std::max(current_state_.speed, 1.0);

    // Square-root controller for smooth arrival without overshoot
    // Calculate max achievable yaw acceleration based on max roll rate
    // alpha_max = (g / V) * roll_rate_max
    // Safety factor 0.8 to ensure we stop in time even with lag
    double max_yaw_accel = (9.81 / speed_safe) * max_roll_rate_ * 0.8;

    double braking_turn_rate = std::sqrt(2.0 * max_yaw_accel * std::abs(yaw_err));

    // P controller for turn rate
    double k_yaw = 0.5;
    double desired_turn_rate = k_yaw * yaw_err;
    
    // Limit desired rate by braking curve
    if (std::abs(desired_turn_rate) > braking_turn_rate)
    {
        desired_turn_rate = (desired_turn_rate > 0) ? braking_turn_rate : -braking_turn_rate;
    }

    if (desired_turn_rate > max_yaw_rate_) desired_turn_rate = max_yaw_rate_;
    if (desired_turn_rate < -max_yaw_rate_) desired_turn_rate = -max_yaw_rate_;

    // Calculate desired roll for coordinated turn: tan(phi) = (omega * V) / g
    double g = 9.81;
    double target_roll = std::atan((desired_turn_rate * std::max(current_state_.speed, 1.0)) / g);
    // Limit roll
    double max_roll = 60.0 * M_PI / 180.0;
    if (target_roll > max_roll) target_roll = max_roll;
    if (target_roll < -max_roll) target_roll = -max_roll;

    // Roll dynamics
    double roll_err = target_roll - current_state_.roll;
    double roll_rate = 2.0 * roll_err;
    if (roll_rate > max_roll_rate_) roll_rate = max_roll_rate_;
    if (roll_rate < -max_roll_rate_) roll_rate = -max_roll_rate_;
    current_state_.roll += roll_rate * dt;

    // Update Yaw (Turn)
    double turn_rate = (g * std::tan(current_state_.roll)) / std::max(current_state_.speed, 1.0);
    current_state_.yaw += turn_rate * dt;
    current_state_.yaw = Tools::normalizeAngle(current_state_.yaw);


    // Altitude Hold -> Pitch Control
    double alt_err = manual_target_.altitude - current_state_.alt;

    // Square-root controller for altitude
    // a_z_max = V * pitch_rate_max
    // Safety factor 0.8
    // speed_safe is already defined above
    double max_climb_accel = speed_safe * max_pitch_rate_ * 0.8;

    double braking_climb_rate = std::sqrt(2.0 * max_climb_accel * std::abs(alt_err));

    // Climb rate proportional to error
    double k_alt = 0.2;
    double desired_climb_rate = k_alt * alt_err;

    if (std::abs(desired_climb_rate) > braking_climb_rate)
    {
        desired_climb_rate = (desired_climb_rate > 0) ? braking_climb_rate : -braking_climb_rate;
    }

    double max_climb_rate = 20.0; // m/s
    if (desired_climb_rate > max_climb_rate) desired_climb_rate = max_climb_rate;
    if (desired_climb_rate < -max_climb_rate) desired_climb_rate = -max_climb_rate;

    // Desired pitch: sin(theta) = Vz / V
    double climb_ratio = desired_climb_rate / std::max(current_state_.speed, 1.0);
    if (climb_ratio > 1.0) climb_ratio = 1.0;
    if (climb_ratio < -1.0) climb_ratio = -1.0;
    double target_pitch = std::asin(climb_ratio);
    double max_pitch = 25.0 * M_PI / 180.0;
    if (target_pitch > max_pitch) target_pitch = max_pitch;
    if (target_pitch < -max_pitch) target_pitch = -max_pitch;

    // Pitch dynamics
    double pitch_err = target_pitch - current_state_.pitch;
    double pitch_rate = 2.0 * pitch_err;
    if (pitch_rate > max_pitch_rate_) pitch_rate = max_pitch_rate_;
    if (pitch_rate < -max_pitch_rate_) pitch_rate = -max_pitch_rate_;
    current_state_.pitch += pitch_rate * dt;

    // Speed Hold
    double speed_err = manual_target_.speed - current_state_.speed;
    double k_speed = 1.0;
    double accel = k_speed * speed_err;
    if (accel > max_accel_) accel = max_accel_;
    if (accel < -max_accel_) accel = -max_accel_;

    current_state_.speed += accel * dt;
    if (current_state_.speed < 0) current_state_.speed = 0;
    if (current_state_.speed > max_speed_) current_state_.speed = max_speed_;
}

void RefinedAircraft::updateAutomatic(double dt)
{
    if (waypoints_.empty()) return;

    // Simple LOS to first waypoint
    Waypoint wp = waypoints_[0];
    
    double dx, dy;
    Tools::lonlat2xy(wp.lon, wp.lat, current_state_.lon, current_state_.lat, dx, dy);
    
    double dist = std::sqrt(dx*dx + dy*dy);
    
    if (dist < 50.0) // Reached waypoint
    {
        waypoints_.erase(waypoints_.begin());
        if (waypoints_.empty()) return;
        wp = waypoints_[0];
        Tools::lonlat2xy(wp.lon, wp.lat, current_state_.lon, current_state_.lat, dx, dy);
    }
    
    // Desired heading
    // Note: xy from lonlat2xy usually: x = East, y = North?
    // Let's verify standard projection logic.
    // If x is East, y is North.
    // Azimuth (Yaw) 0 is North. 90 is East.
    // atan2(x, y) gives angle from North (y axis), clockwise if x is East?
    // atan2(y, x) gives angle from East (x axis), CCW.
    
    // Let's assume North-East-Down or similar.
    // If Yaw=0 is North, Yaw=90 is East.
    // Angle = atan2(x, y) -> returns angle from Y axis (North) towards X axis (East).
    // Yes, atan2(dx, dy).
    
    double target_yaw = std::atan2(dx, dy); 
    
    // Difference
    double yaw_err = target_yaw - current_state_.yaw;
    yaw_err = Tools::normalizeAngle(yaw_err);
    
    // Roll to turn
    // Desired turn rate
    double k_yaw = 0.5;
    double desired_turn_rate = k_yaw * yaw_err;
    if (desired_turn_rate > max_yaw_rate_) desired_turn_rate = max_yaw_rate_;
    if (desired_turn_rate < -max_yaw_rate_) desired_turn_rate = -max_yaw_rate_;
    
    // Desired roll for this turn rate: tan(roll) = (omega * V) / g
    double g = 9.81;
    double target_roll = std::atan((desired_turn_rate * current_state_.speed) / g);
    
    // Update roll
    double roll_err = target_roll - current_state_.roll;
    double roll_rate = 2.0 * roll_err;
    if (roll_rate > max_roll_rate_) roll_rate = max_roll_rate_;
    if (roll_rate < -max_roll_rate_) roll_rate = -max_roll_rate_;
    current_state_.roll += roll_rate * dt;
    
    // Update yaw (coordinated turn)
    double turn_rate = (g * std::tan(current_state_.roll)) / std::max(current_state_.speed, 1.0);
    current_state_.yaw += turn_rate * dt;
    current_state_.yaw = Tools::normalizeAngle(current_state_.yaw);
    
    // Pitch/Altitude
    double alt_err = wp.alt - current_state_.alt;
    double k_alt = 0.1;
    double target_pitch = k_alt * alt_err / std::max(current_state_.speed, 1.0);
    // Limit pitch
    if (target_pitch > 20.0 * M_PI / 180.0) target_pitch = 20.0 * M_PI / 180.0;
    if (target_pitch < -20.0 * M_PI / 180.0) target_pitch = -20.0 * M_PI / 180.0;
    
    double pitch_err = target_pitch - current_state_.pitch;
    double pitch_rate = 1.0 * pitch_err;
    current_state_.pitch += pitch_rate * dt;
    
    // Speed
    double target_speed = wp.speed;
    if (target_speed <= 0) target_speed = 100.0;
    double speed_err = target_speed - current_state_.speed;
    double accel = speed_err;
    if (accel > max_accel_) accel = max_accel_;
    if (accel < -max_accel_) accel = -max_accel_;
    current_state_.speed += accel * dt;
}

void RefinedAircraft::moveLocation(double dt)
{
    // NED frame
    // Vn = V * cos(pitch) * cos(yaw)
    // Ve = V * cos(pitch) * sin(yaw)
    // Vd = -V * sin(pitch)
    
    double Vn = current_state_.speed * std::cos(current_state_.pitch) * std::cos(current_state_.yaw);
    double Ve = current_state_.speed * std::cos(current_state_.pitch) * std::sin(current_state_.yaw);
    double Vh = current_state_.speed * std::sin(current_state_.pitch); // Vertical speed (up positive)
    
    // Update Lat/Lon
    // dLat = Vn / R
    // dLon = Ve / (R * cos(Lat))
    double R = 6378137.0; // Earth radius
    
    double dLat = Vn / R;
    double dLon = Ve / (R * std::cos(Tools::deg2rad(current_state_.lat)));
    
    current_state_.lat += Tools::rad2deg(dLat) * dt;
    current_state_.lon += Tools::rad2deg(dLon) * dt;
    current_state_.alt += Vh * dt;
}

// Tools Implementation

void RefinedAircraft::Tools::lonlat2xy(double loni, double lati,
                                       double origin_loni, double origin_lati,
                                       double &x, double &y)
{
    double R = 6378137.0;
    double dLat = deg2rad(lati - origin_lati);
    double dLon = deg2rad(loni - origin_loni);
    
    // Simple equirectangular projection
    x = dLon * std::cos(deg2rad(origin_lati)) * R;
    y = dLat * R;
}

void RefinedAircraft::Tools::xy2lonlat(double x, double y,
                                       double origin_loni, double origin_lati,
                                       double &loni, double &lati)
{
    double R = 6378137.0;
    double dLat = y / R;
    double dLon = x / (R * std::cos(deg2rad(origin_lati)));
    
    lati = origin_lati + rad2deg(dLat);
    loni = origin_loni + rad2deg(dLon);
}

double RefinedAircraft::Tools::normalizeAngle(double angle)
{
    while (angle > M_PI) angle -= 2 * M_PI;
    while (angle < -M_PI) angle += 2 * M_PI;
    return angle;
}

double RefinedAircraft::Tools::deg2rad(double deg)
{
    return deg * M_PI / 180.0;
}

double RefinedAircraft::Tools::rad2deg(double rad)
{
    return rad * 180.0 / M_PI;
}

double RefinedAircraft::Tools::distance(double lon1, double lat1, double lon2, double lat2)
{
    double x, y;
    lonlat2xy(lon2, lat2, lon1, lat1, x, y);
    return std::sqrt(x*x + y*y);
}
