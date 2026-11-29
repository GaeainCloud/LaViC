
#ifndef MISSILEPRONAV_H
#define MISSILEPRONAV_H

#include <armadillo>
#include <iostream>
#include <mutex>

namespace msslprnv
{
    class MissileProNav
    {
    public:
        MissileProNav();
        ~MissileProNav();

        void configure_missile(std::string missile_name,
                               double missile_max_speed,
                               double missile_max_acceleration,
                               double missile_params_max_thrust,
                               double missile_params_burn_time,
                               double missile_params_fuel_mass,
                               double missile_params_total_mass,
                               double missile_params_drag_coefficient,
                               double missile_params_cross_section_area,
                               double missile_params_lift_coefficient,
                               double missile_params_wing_area);

        void configure_target(double target_max_speed, double target_min_speed);


    public:

        void set_missile_initial_state(double launch_longitude,
                                       double launch_latitude,
                                       double launch_altitude);

        /**
         * @brief set_target_initial_state
         * @param longitude0, target initial longitude
         * @param latitude0, target initial latitude
         * @param altitude0, target initial altitude
         * @param launch_longitude, missile launch longitude
         * @param launch_latitude, missile launch latitude
         * @param launch_altitude, missile launch altitude
         */
        void set_target_initial_state(double longitude0,
                                      double latitude0,
                                      double altitude0,
                                      double launch_longitude,
                                      double launch_latitude,
                                      double launch_altitude);

        void update_target_state(double dt,
                                 double tgt_longitude0,
                                 double tgt_latitude0,
                                 double tgt_altitude0);

        void step(double dt,
                  double &lon,
                  double &lat,
                  double &hgt,
                  int &ref,
                  double &roll,
                  double &pitch,
                  double &yaw,
                  double &azimuth);

        double get_speed();

        int shift_mode(int mode,
                       const std::vector<double> &params,
                       bool performImmediately);

        int get_mode() const;

        double distance_point_to_linesegment(const arma::vec3& pre_position, const arma::vec3& position, const arma::vec3& point);

        double calculate_adaptive_N(double range, double time);

    private:
        class MissileProNavConfigs;
        class Tools
        {
        public:
            static double deg2rad(double deg)
            {
                return deg * arma::datum::pi / 180;
            }
            static double rad2deg(double rad)
            {
                return rad * 180 / arma::datum::pi;
            }

            // [e, n, u] = geodetic2enu(lat, lon, alt, refLat, refLon, refAlt)
            static void geodetic2enu(double lat, double lon, double alt,
                                     double refLat, double refLon, double refAlt,
                                     double &e, double &n, double &u);

            // [lat_deg, lon_deg, alt_m] = enu2geodetic(e, n, u, refLat, refLon,
            // refAlt)
            static void enu2geodetic(double e, double n, double u, double refLat,
                                     double refLon, double refAlt, double &lat_deg,
                                     double &lon_deg, double &alt_m);

            // compute geo distance between two locations
            static double haversine_distance(double lat1, double lon1, double lat2,
                                             double lon2);

            // compute pronav
            static arma::vec3 proportional_navigation(arma::vec3 missile_position,
                                                      arma::vec3 missile_velocity,
                                                      arma::vec3 target_position,
                                                      arma::vec3 target_velocity,
                                                      double N);

            // compute missile thrust
            static double get_thrust(double t,
                                     const MissileProNavConfigs &missile_configs);

            // drag = get_drag(vx, vy, vz, altitude, missile_params)
            static double get_drag(double vx, double vy, double vz, double altitude,
                                   const MissileProNavConfigs &missile_configs);

            // get air density by altitude
            static double get_air_density(double altitude);

            static double get_lift(double vx, double vy, double vz, double altitude,
                                   const MissileProNavConfigs &missile_configs);

            static double get_gravity(double u, double mass);

            static double get_mass_loss(double t, const MissileProNavConfigs &missile_configs);
        };

        class DebugVector {
        public:

            void load(arma::vec3 v) {
                x1 = v(0);
                x2 = v(1);
                x3 = v(2);
            }

            double x1;
            double x2;
            double x3;
        };

    private:

        enum WorkingMode
        {
            Launch = 0,
            SelfDestroy = 1,
            Impact = 2,
            ChangeTargetLocation = 30,
            MagazineTarget = 31,
            AttachedIdle = 999
        };

        /**
         * @brief mode
         *
         * 0 - Launch
         * 1 - SelfDestroy
         * 30 - ChangeTargetLocation
         * 31 - MagazineTarget
         * 999 - AttachedIdle
         */
        int mode_ = AttachedIdle;

        class MissileProNavStates
        {
        public:
            MissileProNavStates();
            ~MissileProNavStates();

            arma::vec3 preposition = {0.0, 0.0, 0.0};
            arma::vec3 position = {0.0, 0.0, 0.0};
            arma::vec3 velocity = {0.0, 0.0, 0.0};
            arma::vec3 acceleration = {0.0, 0.0, 0.0};
            double total_mass;

            double roll_angle;  // in radius
            double pitch_angle; // in radius
            double yaw_angle;   // in radius

            double longitude0;
            double latitude0;
            double altitude0;

            int mode = AttachedIdle;
            double t = 0.0;
        };

        class MissileProNavConfigs
        {
        public:
            MissileProNavConfigs();
            ~MissileProNavConfigs();

            /**
             *
             missile_max_speed = 2200; % 导弹最大速度 m/s
             missile_max_acceleration = 80; % 导弹最大加速度 m/s²
             missile_params = struct();
             missile_params.max_thrust = 1200000; % N
             missile_params.burn_time = 180; % s
             missile_params.fuel_mass = 18000; % kg
             missile_params.dry_mass = 6000;
             missile_params.drag_coefficient = 0.6;
             missile_params.cross_section_area = 1.7; % m^2
             missile_params.lift_coefficient = 0.25;
             missile_params.wing_area = 2.5; % m^2
             *
             */
            std::string missile_name;
            double missile_max_speed;
            double missile_max_acceleration;
            double missile_params_max_thrust;
            double missile_params_burn_time;
            double missile_params_fuel_mass;
            double missile_params_total_mass;
            double missile_params_drag_coefficient;
            double missile_params_cross_section_area;
            double missile_params_lift_coefficient;
            double missile_params_wing_area;

            double collision_threshold = 50; // 导弹碰撞目标的距离阈值 (米)
        };

    private:
        class TargetConfigs
        {
        public:
            TargetConfigs();
            ~TargetConfigs();

            /**
             *
             target_max_speed = 600; % 目标最大速度 m/s
             % target_min_speed = 0;
             % 目标最小速度 m/s (目标可能停止)
             *
             */
            double target_max_speed;
            double target_min_speed;
        };

        class TargetState
        {
        public:
            TargetState();
            ~TargetState();

            arma::vec3 position;
            arma::vec3 velocity;

            double longitude0;
            double latitude0;
            double altitude0;

            double current_longitude;
            double current_latitude;
            double current_altitude;

            double prev_longitude;
            double prev_latitude;
            double prev_altitude;
        };

        MissileProNavConfigs m_missile_configs;
        TargetConfigs m_target_configs;

        MissileProNavStates m_missile_state;
        TargetState m_target_state;

    private:
        std::mutex shift_mode_mutex_;
        std::mutex step_mutex_;

    private:

        // reset to false
        void reset_missile_initialized();
        // reset to false
        void reset_target_initially_magazined();

        // set to true
        void set_missile_initialized();
        // set to true
        void set_target_initially_magazined();

        bool is_missile_initialized();
        bool is_target_initially_magazined();

        std::atomic_bool missile_initialized_ = false;
        std::atomic_bool target_initially_magazined_ = false;
    };
} // namespace msslprnv

#endif // MISSILEPRONAV_H
