#ifndef LoiterMunition_H
#define LoiterMunition_H

#include <vector>
#include <mutex>
#include <armadillo>

class LoiterMunition
{
public:
    LoiterMunition();

    void init(double V_max,
              double V_min,
              double V_tkf,
              double V_lnd,
              double a_max,
              double omega_max,
              double d_slow);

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

    int getMode() const;
    void setMode(int mode);

    // 初始化模型
    /**
     * @brief resetMode
     *
     * @param target_lon0
     * @param target_lat0
     * @param target_alt0
     * @param target_azimuth
     * @param target_speed
     * 初始化模型，起始位置重新设定，并设定平台航向，让舰载机重新回到移动起降平台
     */
    void resetTargetMode(double target_lon0,
                   double target_lat0,
                   double target_alt0,
                   double target_azimuth,
                   double target_speed);

    double getTargetAzimuth() const;
    double getTargetSpeed() const;

    /**
     * @brief resetPlatformMode
     *
     * @param platform_lon0
     * @param platform_lat0
     * @param platform_alt0
     * @param platform_azimuth
     * @param platform_speed
     * 初始化模型，起始位置重新设定，并设定平台航向，让舰载机重新回到移动起降平台
     */
    void resetPlatformMode(double platform_lon0,
                           double platform_lat0,
                           double platform_alt0,
                           double platform_azimuth,
                           double platform_speed);


    double getPlatformAzimuth() const;
    double getPlatformSpeed() const;
    /**
     * @brief stopAndResetMode
     * 后台调用了resetMode，并添加了现有的平台参数
     */
    void stopAndResetMode();

    /**
     * @brief shiftMode
     * @param mode 执行模式
     * @param params 执行参数
     * @param performImmediately 是否立即执行，如果立即执行，积累航路点列表将会被清空，换成当前指令立即执行
     * 不同模式下参数列表不同
     * @return error code, 0 means OK
     */
    int shiftMode(int mode,
                  const std::vector<double> &params,
                  bool performImmediately);



private:

    /**
     * @brief adjustVelocity
     * 根据距离下一个目标的距离实现调速
     * @param distance
     */
    void adjustVelocity(double distance);

private:
    enum WorkingMode
    {
        LaunchTakeOff = 0,
        ConfirmAttack = 1,
        Form8Loitering = 2,
        CancelAttack = 3,
        NewHeading = 20,
        NewHeadings = 21,
        PolygonHeadings = 22,
        ChangeTargetParams = 31,
        AttachedIdle = 999
    };

    /**
     * @brief mode
     *
     * 0 - LaunchTakeOff
     * 1 - ConfirmAttack
     * 2 - Form8Loitering
     * 3 - CancelAttack
     * 20 - NewHeading
     * 21 - NewHeadings
     * 22 - PolygonHeadings
     * 31 - ChangeTargetParams
     * 999 - AttachedIdle
     */
    int mode_ = AttachedIdle;



    double V_max_;
    double V_min_;
    double V_tkf_; // 起飞速度 220kmh
    double V_lnd_; // 降落速度 220kmh
    double a_max_;
    double omega_max_;
    double d_slow_;


    // 更新下一个坐标点的进近距离，同时也是转弯半径
    double approaching_radius_ratio_ = 1.2;
    double approaching_radius_ = 500.0;
    double takeoff_extension_length_ = 1200.0;
//    double landing_extension_length_ = 12000.0;

private:
    class Tools;
    class Location
    {
    public:
        // 默认构造函数
        Location() : lon_(0.0), lat_(0.0), alt_(0.0) {}
        Location(double lon, double lat, double alt)
            : lon_(lon), lat_(lat), alt_(alt) {}

        void get(double &lon, double &lat, double &alt) const
        {
            lon = lon_;
            lat = lat_;
            alt = alt_;
        }
        void set(double lon, double lat, double alt)
        {
            lon_ = lon;
            lat_ = lat;
            alt_ = alt;
        }

        void toPosition(const Location &refLoc, arma::vec3 &pos) const
        {
            Tools::lonlat2xy(lon_, lat_, refLoc.lon_, refLoc.lat_, pos(0), pos(1));
            pos(2) = alt_;
        }

        void fromPosition(const Location &refLoc, const arma::vec3 &pos)
        {
            Tools::xy2lonlat(pos(0), pos(1), refLoc.lon_, refLoc.lat_, lon_, lat_);
            alt_ = pos(2);
        }

        void fromLocation(const Location &refLoc) {
            lon_ = refLoc.lon_;
            lat_ = refLoc.lat_;
            alt_ = refLoc.alt_;
        }

        static double distance(const Location &loc1, const Location &loc2);
        static bool appoxVicinity(const Location &loc1, const Location &loc2, double epsilon);

        double lon_;
        double lat_;
        double alt_;
    };

    class Attitude
    {
    public:
        // 默认构造函数
        Attitude() : roll_(0.0), pitch_(0.0), yaw_(0.0) {}
        Attitude(double roll, double pitch, double azimuth)
            : roll_(roll), pitch_(pitch), yaw_(azimuth) {}
        void get(double &roll, double &pitch, double &azimuth) const
        {
            roll = roll_;
            pitch = pitch_;
            azimuth = yaw_;
        }
        void set(double roll, double pitch, double azimuth)
        {
            roll_ = roll;
            pitch_ = pitch;
            yaw_ = azimuth;
        }

        void fromAttitude(const Attitude &refAtt) {
            roll_ = refAtt.roll_;
            pitch_ = refAtt.pitch_;
            yaw_ = refAtt.yaw_;
        }

        double roll_;
        double pitch_;
        double yaw_;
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
    class Tools
    {
    public:
        static double lonlat_distance(double lon1,
                                      double lat1,
                                      double lon2,
                                      double lat2);
        static double lonlatalt_distance(double lon1,
                                         double lat1,
                                         double alt1,
                                         double lon2,
                                         double lat2,
                                         double alt2);
        static double lonlatalt_distance(Location loc1,
                                         Location loc2);

        static void lonlat2xy(double loni, double lati,
                              double origin_loni,
                              double origin_lati,
                              double &x,
                              double &y);

        static void xy2lonlat(double x, double y,
                              double origin_loni, double origin_lati,
                              double &loni, double &lati);

        /**
         * @brief translate_lon_lat
         * @param lonref, longitude reference
         * @param latref, latitude reference
         * @param transdist, translation distance
         * @param direction, direction ranges continuously and in period
         *                   North 0, East 90deg, South 180deg, West 270deg, for reference
         * @param lon, result longitude
         * @param lat, result latitude
         */
        static void lonlat_translate(const double lonref,
                                     const double latref,
                                     const double transdist,
                                     const double direction,
                                     double &lon,
                                     double &lat);

        /**
         * @brief lonlat_rotate
         * 按照lonref/latref参考点旋转lon/lat一个theta角度，逆时针为正，到lonr/latr
         * @param lonref
         * @param latref
         * @param lon
         * @param lat
         * @param theta
         * @param lonr
         * @param latr
         */
        static void lonlat_rotate(const double lonref,
                                  const double latref,
                                  const double lon,
                                  const double lat,
                                  const double theta,
                                  double &lonr,
                                  double &latr);

        /**
         * @brief azimuth2angle
         * @param azimuth azimuth 0~360
         * @return 0~360 convert to angle in degree for xy frame angle
         */
        static double azimuth2angle(double azimuth_dgr);

        /**
         * @brief angle2azimuth
         * @param angle_dgr angle in degree
         * @return angle in degree to 0~360 azimuth
         */
        static double angle2azimuth(double angle_dgr);

    private:
        static double longitude_scale(double lat);
    };

private:


    class LoiterHold
    {
    public:
        LoiterHold() : center_(0.0, 0.0, 0.0), radius_(0.0), duration_(0.0) {}
        LoiterHold(Location center, double radius, double duration)
            : center_(center), radius_(radius), duration_(duration) {}
        void reset(Location center, double radius, double offset_distance)
        {
            center_.lon_ = center.lon_;
            center_.lat_ = center.lat_;
            center_.alt_ = center.alt_;

            auto lontrans = 0.0;
            auto lattrans = 0.0;
            Tools::lonlat_translate(center.lon_, center.lat_, offset_distance, 0.0, lontrans, lattrans);

            center_offset_.lon_ = lontrans;
            center_offset_.lat_ = lattrans;
            center_offset_.alt_ = center.alt_;

            radius_ = radius;
            duration_ = 0.0;
            tangent_position_ = arma::vec3{0.0,0.0,0.0};
        }

        Location center_;
        Location center_offset_;
        arma::vec3 tangent_position_ = {0.0,0.0,0.0}; // 记录切点位置，后续盘旋的位置偏移量都是相对于切入点位置进行转动
        double radius_;
        double duration_ = 0.0;  // 上圆周的时间

    };

private:

    /**
     * @brief losHeading1stTargetLocation
     * LOS视线角方法实现目标跟踪
     * @param time_step
     * @param target_location
     * @param target_attitude
     */
    void losHeading1stTargetLocation(double time_step,
                                     Location target_location,
                                     Attitude target_attitude);

    void prepare_loiter(Location loiter_center);

    /**
     * @brief loiter
     * 围绕loiter_hold_中存储的数据进行盘旋飞行
     * @param dt, 时间步长s
     *
     */
    void loiter(double dt);

public:

    void clearPolygonHeadings();

    void stashPolygonHeadings(Location polygon_node_location_stash, // 多边形目标位置缓存
                              Attitude polygon_node_attitude_stash, // 多目标过点姿态缓存
                              int      polygon_node_mode_stash);    // 运行模式缓存

    void copyLoadStashedPolygonHeadings();

//    bool hasTarget() const;
//    void setHasTarget(bool newHasTarget);

private:
    // 初始位置
    Location location0_;

private:
    bool isCruising() const;
    void setCruising(bool cruising);
    
private:
    bool cruising_ = false;

//private:

//    /**
//     * @brief hasTarget_
//     * 当前是否有可打击目标设定
//     */
//    bool hasTarget_ = false;

private:

    /**
     * 打击通道，尾随追击打击
     */
    std::vector<double> attacking_distances_ratios_   = {approaching_radius_ratio_ * 3,
                                                       approaching_radius_ratio_ * 2.5,
                                                       approaching_radius_ratio_ * 2.0,
                                                       approaching_radius_ratio_ * 1.7,
                                                       approaching_radius_ratio_ * 1.5,
                                                       approaching_radius_ratio_ * 1.3};
    std::vector<double> attacking_heights_   = {  366,  183,  183,  122,   92,  61};

    /**
     * 取消打击通道
     */
    std::vector<double> cancel_attacking_distance_ratios_ = {approaching_radius_ratio_ * 1.2,
                                                             approaching_radius_ratio_ * 1.5};
    std::vector<double> cancel_attacking_heights_   = { 61,   366};


private:
    // 多目标位置
    std::vector<Location> target_location_list_;
    // 多目标过点姿态
    std::vector<Attitude> target_attitude_list_;
    // 运行模式
    std::vector<int> target_mode_list_;

private:

    // 多边形目标位置缓存
    std::vector<Location> polygon_location_stash_;
    // 多目标过点姿态缓存
    std::vector<Attitude> polygon_attitude_stash_;
    // 运行模式缓存
    std::vector<int>      polygon_mode_stash_;

private:
    // 当前位置
    Location current_location_;
    // 当前姿态
    Attitude current_attitude_;
    // 当前速度
    arma::vec3 current_velocity_;

    // 期望半径
    double ideal_turn_radius_ = approaching_radius_;

    double pre_target_yaw_dgr_ = 0.0;

private:
    // 目标位置
    Location target_location_;
    // 目标速度
    arma::vec3 target_velocity_;
    // 目标运动方位
    double target_azimuth_ = 0.0;

private:
    // 起降平台位置
    Location platform_location_;
    // 起降平台速度
    arma::vec3 platform_velocity_;
    // 起降平台运动方位
    double platform_azimuth_ = 0.0;

private:
    // 盘旋参数状态存储
    LoiterHold loiter_hold_;

private:
    std::mutex shift_mode_mutex_;
    std::mutex immediate_wps_clear_mutex_;
    std::mutex step_mutex_;
};

#endif // LoiterMunition_H
