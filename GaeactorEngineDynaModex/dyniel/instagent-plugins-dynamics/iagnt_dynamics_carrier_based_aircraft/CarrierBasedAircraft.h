#ifndef CARRIERBASEDAIRCRAFT_H
#define CARRIERBASEDAIRCRAFT_H

#include <vector>
#include <mutex>
#include <armadillo>

class CarrierBasedAircraft
{
public:
    CarrierBasedAircraft();

    void init(const double& V_max,
              const double& V_min,
              const double& V_tkf,
              const double& V_lnd,
              const double& a_max,
              const double& omega_max,
              const double& d_slow,
              const double& _landing_distance,
              const double& loiter_limit);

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
     * @param platform_lon0
     * @param platform_lat0
     * @param platform_alt0
     * @param platform_azimuth
     * @param platform_speed
     * 初始化模型，起始位置重新设定，并设定平台航向，让舰载机重新回到移动起降平台
     */
    void resetMode(double platform_lon0,
                   double platform_lat0,
                   double platform_alt0,
                   double platform_azimuth,
                   double platform_speed);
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


    void append_polygon_waypoint(double lon, double lat, double alt);

    double get_platform_azh() const;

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
        ReturnCarrier = 1,
        Loitering = 2,
        GoAround = 3,
        NewHeading = 20,
        NewHeadings = 21,
        PolygonHeadings = 22,
        ChangePlatformParams = 31,
        ChangePlatformParamsToUpdateCurLocation = 32,
        AttachedIdle = 999
    };

    /**
     * @brief mode
     *
     * 0 - EjectTakeOff
     * 1 - ReturnCarrier
     * 2 - Loitering
     * 3 - GoAround
     * 20 - NewHeading
     * 21 - NewHeadings
     * 22 - PolygonHeadings
     * 31 - ChangePlatformParams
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
    double landing_distance;
    double loiter_limit_;  // 盘旋判定

    /**
     *
     *
     *  1.接近点
     *  2.正常降落航线
     *  3.在1520米高度将速度降至10米/秒
     *  4.距移动平台16100米时，高度降至366米，并调整飞行姿态
     *  5.距移动平台9660米时，将高度降至183米
     *  6.距移动平台2010米，保持183米高度，准备着陆
     *  7.距移动平台1610米，高度降至122米
     *  8.距移动平台1200米，根据菲涅尔光学助降系统的灯光信号指示调整进场高度
     *  9.距移动平台800米，高度降至61米
     *  10.如果复飞警示灯亮起，飞行员必须立即拉起，爬升至366米
     *  11.爬升后以25°坡度左转准备进入降落航航
     *  12.进入降落航线，保持366米高度
     *  13.继续保持366米高度
     *  14.以18-22°坡度左转再次进入降落航线
     */

    /**
     * @brief left_offset_distance_
     * 面向移动平台前进方向，移动平台的舰岛在右侧，因而降落通道和起飞复飞通道一般在左侧拓展盘旋进场点
     */
    double left_offset_distance_ = 7000.0;

    /**
     * 降落通道
     */
    std::vector<double> landing_distances_ = {16100, 9660, 2010, 1610, 1200, 800};
    std::vector<double> landing_heights_   = {  366,  183,  183,  122,   92,  61};


    /**
     * 复飞通道
     */
    std::vector<double> goaround_distances_ = {800, 16100};
    std::vector<double> goaround_heights_   = { 61,   366};


    // 更新下一个坐标点的进近距离，同时也是转弯半径
    double approaching_radius_ratio_ = 1.2;
    double approaching_radius_ = 3500.0;
    double takeoff_extension_length_ = 6000.0;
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

        static bool hasSignChanged(double a, double b, double epsilon = 1e-9) {

            bool is_a_positive = (a > epsilon);
            bool is_a_negative = (a < -epsilon);
            bool is_b_positive = (b > epsilon);
            bool is_b_negative = (b < -epsilon);

            return (is_a_positive && is_b_negative) || (is_a_negative && is_b_positive);
        }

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

    bool verifyHeading(double prediction_distance);

    void prepare_loiter(Location loiter_center);

    /**
     * @brief loiter
     * 围绕loiter_hold_中存储的数据进行盘旋飞行
     * @param dt, 时间步长s
     *
     */
    void loiter(double dt);

    double adaptiveLookahead(double d2tgt, double cross_track_error) {
        const double min_lookahead = 50.0;  // 最小前视距离(米)
        const double max_lookahead = 500.0; // 最大前视距离(米)
        const double k = 0.5;               // 衰减系数

        // 指数衰减公式：横向误差越小，前视距离越小
        return min_lookahead + (max_lookahead - min_lookahead) *
                                   exp(-k * fabs(cross_track_error));
    }

    // 角度差计算（处理圆周问题）
    double angleDifference(double a) {
        double diff = a;
        while (diff > 360.0) diff -= 360.0;
        while (diff < -360.0) diff += 360.0;
        return diff;
    }

public:

    void clearPolygonHeadings();

    void stashPolygonHeadings(Location polygon_node_location_stash, // 多边形目标位置缓存
                              Attitude polygon_node_attitude_stash, // 多目标过点姿态缓存
                              int      polygon_node_mode_stash);    // 运行模式缓存

    void copyLoadStashedPolygonHeadings();

private:
    // 初始位置
    Location location0_;

private:
    bool isCruising() const;
    void setCruising(bool cruising);
    
private:
    bool cruising_ = false;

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
    arma::vec3 current_velocity_ = {0.0,0.0,0.0};;

    // 期望半径
    double ideal_turn_radius_ = approaching_radius_;

    double pre_target_yaw_dgr_ = 0.0;
    bool clockwise = true;
    bool clockwise_init = false;
    bool clockwise_lock = false;

private:
    // 起降平台位置
    Location platform_location_;
    // 起降平台速度
    arma::vec3 platform_velocity_ = {0.0,0.0,0.0};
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

#endif // CARRIERBASEDAIRCRAFT_H
