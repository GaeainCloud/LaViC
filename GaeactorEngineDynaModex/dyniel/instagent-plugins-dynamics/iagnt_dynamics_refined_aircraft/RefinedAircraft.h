#ifndef REFINED_AIRCRAFT_H
#define REFINED_AIRCRAFT_H

#include <vector>
#include <mutex>
#include <armadillo>
#include <cmath>

class RefinedAircraft
{
public:
    RefinedAircraft();
    ~RefinedAircraft();

    enum WorkingMode
    {
        Idle = 0,
        ManualControl = 1,
        AutomaticNavigation = 2,

        ManualControlHeading = 10,
        ManualControlAltitude = 11,
        ManualControlSpeed = 12,
    };

    struct ManualTarget
    {
        double heading; // degrees, 0-360
        double altitude; // meters
        double speed; // m/s
    };

    void init(double lat0, double lon0, double alt0, double speed0, double heading0);
    void init_constraints(double max_speed, double min_speed, double max_roll_rate, double max_pitch_rate, double max_yaw_rate, double max_accel);

    void step(double dt,
              double &lon,
              double &lat,
              double &hgt,
              int &ref,
              double &roll,
              double &pitch,
              double &yaw,
              double &azimuth);

    // Mode management
    void setMode(int mode);
    int getMode() const;
    void shift_mode(int mode,
                  const std::vector<double> &params,
                  bool performImmediately);

    // Manual control interface
    void setManualTargets(double heading, double altitude, double speed);
    void updateManualTarget(const std::string& param, double value);

    // Automatic control interface (waypoints)
    void clearWaypoints();
    void addWaypoint(double lon, double lat, double alt, double speed);

    double getSpeed() const;

private:
    // Dynamics parameters
    double max_speed_ = 300.0; // m/s
    double min_speed_ = 10.0;  // m/s
    double max_roll_rate_ = 4.5 * 3.14159 / 180.0; // rad/s
    double max_pitch_rate_ = 3.0 * 3.14159 / 180.0; // rad/s
    double max_yaw_rate_ = 10.52 * 3.14159 / 180.0; // rad/s
    double max_accel_ = 20.0; // m/s^2

    // State
    struct State
    {
        double lat;
        double lon;
        double alt;
        double roll;
        double pitch;
        double yaw; // azimuth (0-360 deg or rad?) usually rad in calc, deg in interface
        double speed;
    } current_state_;

    int mode_ = Idle;
    ManualTarget manual_target_ = {0.0, 0.0, 0.0};

    struct Waypoint
    {
        double lat;
        double lon;
        double alt;
        double speed;
    };
    std::vector<Waypoint> waypoints_;

    std::mutex mutex_;

    // Helper functions
    void updateManual(double dt);
    void updateAutomatic(double dt);
    
    // Utility functions for geo-coordinates
    void moveLocation(double dt);
    
    // Tools class for calculations (simplified version of CarrierBasedAircraft::Tools)
    class Tools
    {
    public:
        static void lonlat2xy(double loni, double lati,
                              double origin_loni,
                              double origin_lati,
                              double &x,
                              double &y);

        static void xy2lonlat(double x, double y,
                              double origin_loni, double origin_lati,
                              double &loni, double &lati);
        
        static double normalizeAngle(double angle);
        static double deg2rad(double deg);
        static double rad2deg(double rad);
        static double distance(double lon1, double lat1, double lon2, double lat2);
    };
};

#endif // REFINED_AIRCRAFT_H
