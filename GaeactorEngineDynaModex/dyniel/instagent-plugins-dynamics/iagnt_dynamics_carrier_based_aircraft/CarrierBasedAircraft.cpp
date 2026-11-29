#include "CarrierBasedAircraft.h"

#define MIN_DISTANCE (50.0f)
CarrierBasedAircraft::CarrierBasedAircraft()
{
}

void CarrierBasedAircraft::init(const double& V_max,
                                const double& V_min,
                                const double& V_tkf,
                                const double& V_lnd,
                                const double& a_max,
                                const double& omega_max,
                                const double& d_slow,
                                const double& _landing_distance,
                                const double& loiter_limit)
{
    V_max_ = V_max;
    V_min_ = V_min;
    landing_distance = _landing_distance;

    V_tkf_ = V_tkf;
    if (V_tkf_ < V_min)
    {
        V_tkf_ = V_min;
    }

    V_lnd_ = V_lnd;
    if (V_lnd_ < V_min)
    {
        V_lnd_ = V_min;
    }

    a_max_ = a_max;
    omega_max_ = omega_max;
    d_slow_ = d_slow;

    loiter_limit_ = loiter_limit;
}

void CarrierBasedAircraft::step(double time_step,
                                double &lon,
                                double &lat,
                                double &hgt,
                                int &ref,
                                double &roll,
                                double &pitch,
                                double &yaw,
                                double &azimuth)
{
    // 锁住上下文避免并发竞争读写
    std::lock_guard<std::mutex> lock(step_mutex_);

    // 目标点不为空，判断目标点大小
    auto ntargets = target_location_list_.size();
    // std::cout << "mode: " << this->mode_ << " ntargets: " << ntargets << std::endl;
    switch (ntargets)
    {
    case 0:
    {
        if (this->mode_ == AttachedIdle) {
            current_location_ = this->platform_location_;
            current_attitude_.roll_ = 0.0;
            current_attitude_.pitch_ = 0.0;
            current_attitude_.yaw_ = Tools::azimuth2angle(this->platform_azimuth_);
            // current_velocity_ = this->platform_velocity_;
        }
        else if (getMode() != ReturnCarrier)
        {
            if (getMode() == PolygonHeadings) {
                // 再次运行
                copyLoadStashedPolygonHeadings();
            } else {
                // 运行盘旋状态
                loiter(time_step);
                // 切换当前状态为盘旋状态
                setMode(Loitering);
            }
        }
        else
        {

            // 返航情况
            auto distance = Tools::lonlatalt_distance(current_location_,
                                                      platform_location_);
            Attitude att(0.0, 0.0, this->platform_azimuth_);
            losHeading1stTargetLocation(time_step,
                                        this->platform_location_,
                                        att);
            setMode(ReturnCarrier);

            // 根据距离切换速度向量
            adjustVelocity(distance);

            if (distance < MIN_DISTANCE)
            {
                setCruising(false);
                // 停下，所有状态复位
                stopAndResetMode();

            }
        }
        break;
    }
    case 1:
    {
        // 只有一个目标点，根据距离目标点距离判断动作
        // 如果距离过小则认为到达目标点，此时可以删除目标点后做盘旋动作
        // 如果距离过大则认为需要调整航向和高度，继续飞向目标点
        auto distance = Tools::lonlatalt_distance(current_location_,
                                                  target_location_list_[0]);

        if (distance > approaching_radius_ratio_ * approaching_radius_)
        {
            losHeading1stTargetLocation(time_step,
                                        target_location_list_[0],
                                        target_attitude_list_[0]);
            setMode(target_mode_list_[0]);
            // 根据距离切换速度向量
            adjustVelocity(distance);
        }
        else
        {
            // 准备清理掉第一个目标点
            // 因为只剩下一个目标点，此时需要将目标点参数加载到盘旋状态
            // 准备切换到盘旋状态
            if (getMode() != ReturnCarrier)
            {
                prepare_loiter(target_location_list_[0]);
            }

            if (getMode() != Loitering){
                // 已经过于接近目标航点，此时删除目标点
                target_location_list_.erase(target_location_list_.begin());
                target_attitude_list_.erase(target_attitude_list_.begin());
                target_mode_list_.erase(target_mode_list_.begin());

                if (getMode() != ReturnCarrier)
                {
                    // 运行盘旋状态
                    loiter(time_step);
                    // 切换当前状态为盘旋状态
                    setMode(Loitering);
                }
            } else {
                losHeading1stTargetLocation(time_step,
                                            target_location_list_[0],
                                            target_attitude_list_[0]);
                setMode(target_mode_list_[0]);
                // 根据距离切换速度向量
                adjustVelocity(distance);
            }
        }
        break;
    }
    default:  // more than 1
    {
        auto distance = Tools::lonlatalt_distance(current_location_,
                                                  target_location_list_[0]);

        if (distance > approaching_radius_ratio_ * approaching_radius_)
        {
            losHeading1stTargetLocation(time_step,
                                        target_location_list_[0],
                                        target_attitude_list_[0]);
            setMode(target_mode_list_[0]);
            // 根据距离切换速度向量
            adjustVelocity(distance);
        }
        else
        {
            // 已经过于接近目标航点，此时删除目标点
            target_location_list_.erase(target_location_list_.begin());
            target_attitude_list_.erase(target_attitude_list_.begin());
            target_mode_list_.erase(target_mode_list_.begin());
        }
        break;
    }

    }

    // lon/lat/alt/ref/roll/pitch/yaw/azimuth
    // 更新位置和姿态数据到接口

    lon = current_location_.lon_;
    lat = current_location_.lat_;
    hgt = current_location_.alt_;
    ref = 0;

    roll = current_attitude_.roll_;
    pitch = current_attitude_.pitch_;
    yaw = current_attitude_.yaw_;
    azimuth = Tools::angle2azimuth(yaw);

}

double CarrierBasedAircraft::get_speed()
{
    return arma::norm(this->current_velocity_);
}

int CarrierBasedAircraft::getMode() const
{
    return mode_;
}

void CarrierBasedAircraft::setMode(int mode)
{
    this->mode_ = mode;
}

void CarrierBasedAircraft::resetMode(double platform_lon0,
                                     double platform_lat0,
                                     double platform_alt0,
                                     double platform_azimuth,
                                     double platform_speed)
{
    this->mode_ = AttachedIdle;
    this->location0_.set(platform_lon0, platform_lat0, platform_alt0);
    this->current_location_.set(platform_lon0, platform_lat0, platform_alt0);
    this->current_velocity_ = {0.0, 0.0, 0.0};
    this->target_location_list_.clear();
    this->target_attitude_list_.clear();
    this->platform_location_.set(platform_lon0, platform_lat0, platform_alt0);

    const auto cnstpi = arma::datum::pi;

    // 使用方位角计算航向速度
    auto angle_dgr = Tools::azimuth2angle(platform_azimuth);
    auto angle_rds = angle_dgr / 180.0 * cnstpi;

    this->platform_velocity_(0) = platform_speed * std::cos(angle_rds);
    this->platform_velocity_(1) = platform_speed * std::sin(angle_rds);
    this->platform_velocity_(2) = 0.0;

    this->platform_azimuth_ = platform_azimuth;
}

void CarrierBasedAircraft::stopAndResetMode()
{
    resetMode(this->platform_location_.lon_,
              this->platform_location_.lat_,
              this->platform_location_.alt_,
              this->platform_azimuth_,
              arma::norm(this->platform_velocity_, 2));
}

void CarrierBasedAircraft::append_polygon_waypoint(double lon, double lat, double alt)
{
    Location target_loc;
    target_loc.lon_ = lon;
    target_loc.lat_ = lat;
    target_loc.alt_ = alt;

    Attitude target_att;
    target_att.roll_ = 0.0;
    target_att.pitch_ = 0.0;
    target_att.yaw_ = 0.0;

    this->target_location_list_.push_back(target_loc);
    this->target_attitude_list_.push_back(target_att);
    this->target_mode_list_.push_back(PolygonHeadings);

    this->stashPolygonHeadings(target_loc,
                               target_att,
                               PolygonHeadings);
}

double CarrierBasedAircraft::get_platform_azh() const
{
    return this->platform_azimuth_;
}

int CarrierBasedAircraft::shiftMode(int mode,
                                    const std::vector<double> &params,
                                    bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);

    auto error = 0;

    switch (mode)
    {
    case LaunchTakeOff:
    {
        // params, longitude, latitude, altitude, speed
        if (params.size() != 4)
        {
            error = 1;
            break;
        }

        if (isCruising())
        {
            // 已经是巡航状态时，不能再次起飞
            error = 2;
            break;
        }

        // 弹射起飞只会在上一步骤是附着空闲状态下方能切换
        // 注意此时mode尚未被刷新
        if (AttachedIdle == getMode())
        {

            {
                /**
                 *
                 *   起飞拓展点
                 *          +-----------------+
                 *          |                  \
                 *  --------+                   +-------------T-----
                 *          |                  /              |
                 *          +-----------------+               +---takeoff_lon/lat_ext
                 *
                 *
                 *
                 */
                // 起飞经度纬度拓展点
                double takeoff_lon_ext = 0.0;
                double takeoff_lat_ext = 0.0;
                Tools::lonlat_translate(this->platform_location_.lon_,
                                        this->platform_location_.lat_,
                                        this->takeoff_extension_length_,
                                        this->platform_azimuth_,
                                        takeoff_lon_ext,
                                        takeoff_lat_ext);
                Location target_takeoff_loc;
                target_takeoff_loc.lon_ = takeoff_lon_ext;
                target_takeoff_loc.lat_ = takeoff_lat_ext;
                target_takeoff_loc.alt_ = this->platform_location_.alt_;

                Attitude target_takeoff_att;
                target_takeoff_att.roll_ = 0.0;
                target_takeoff_att.pitch_ = 0.0;
                target_takeoff_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_takeoff_loc);
                this->target_attitude_list_.push_back(target_takeoff_att);
                this->target_mode_list_.push_back(LaunchTakeOff);
            }

            {
                /**
                 *
                 *   起飞拓展点调整点
                 *          +-----------------+
                 *          |                  \
                 *  --------+                   +-------------T-----
                 *          |                  /              |
                 *          +-----------------+               +---takeoff_lon/lat_ext
                 *
                 *
                 *
                 *                                                     HOLD target_takeoff_loc_hold
                 *     T ---> HOLD
                 *
                 *
                 */
                // 要求params，满足目标经度、纬度和高度点，这些点要距离
                // 且上一个模式点是附着空闲状态
                Location target_takeoff_loc_hold;
                target_takeoff_loc_hold.lon_ = params.at(0);
                target_takeoff_loc_hold.lat_ = params.at(1);
                target_takeoff_loc_hold.alt_ = params.at(2);

                Attitude target_takeoff_att_hold;
                target_takeoff_att_hold.roll_ = 0.0;
                target_takeoff_att_hold.pitch_ = 0.0;
                target_takeoff_att_hold.yaw_ = 0.0;

                this->target_location_list_.push_back(target_takeoff_loc_hold);
                this->target_attitude_list_.push_back(target_takeoff_att_hold);
                this->target_mode_list_.push_back(LaunchTakeOff);
            }

            {
                // 提取平台方向，设定速度作为起飞速度
                const auto cnstpi = arma::datum::pi;
                auto speed = params.at(3);
                if (fabs(speed) < 50.0)
                {
                    speed = this->V_tkf_;
                    auto az = this->platform_azimuth_;
                    auto angle_dgr = Tools::azimuth2angle(az);
                    auto angle_rds = angle_dgr / 180.0 * cnstpi;
                    this->current_velocity_(0) = speed * std::cos(angle_rds);
                    this->current_velocity_(1) = speed * std::sin(angle_rds);
                    this->current_velocity_(2) = 0.0;
                }
            }

            // 切换到起飞模式
            this->setCruising(true);
        }
        break;
    }
    case ReturnCarrier:
    {
        /**
         *
         * 返航可以不指定参数，全靠平台位置指引返航过程
         *
         */
//        if (params.size() != 3)
//        {
//            error = 1;
//            break;
//        }

        if (!isCruising())
        {
            // 已经是附着空闲状态时，不能再次返回航母
            error = 2;
            break;
        }

        // 返回航母只会在上一步骤是巡航状态下方能切换
        if (isCruising())
        {

            if (performImmediately) {
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }
            auto add_ingres_point = [this](){

                auto distance = this->landing_distances_.at(0);
                auto height   = this->landing_heights_.at(0);

                double landing_lon_hold = 0.0;
                double landing_lat_hold = 0.0;
                Tools::lonlat_translate(this->platform_location_.lon_,
                                        this->platform_location_.lat_,
                                        -distance,
                                        this->platform_azimuth_,
                                        landing_lon_hold,
                                        landing_lat_hold);

                // 起降平台前进方向正左方方位角一定是方位角减去90度
                auto new_azimuth = this->platform_azimuth_ - 90.0;
                if (new_azimuth < 0) {
                    new_azimuth = new_azimuth + 360.0;
                }
//                if (new_azimuth > 360) {
//                    new_azimuth = new_azimuth - 360.0;
//                }

                Tools::lonlat_translate(landing_lon_hold,
                                        landing_lat_hold,
                                        left_offset_distance_,
                                        new_azimuth,
                                        landing_lon_hold,
                                        landing_lat_hold);

                Location target_landing_loc;
                target_landing_loc.lon_ = landing_lon_hold;
                target_landing_loc.lat_ = landing_lat_hold;
                target_landing_loc.alt_ = height;

                Attitude target_landing_att;
                target_landing_att.roll_ = 0.0;
                target_landing_att.pitch_ = 0.0;
                target_landing_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_landing_loc);
                this->target_attitude_list_.push_back(target_landing_att);
                this->target_mode_list_.push_back(ReturnCarrier);

            };

            // 加载起飞通道点
            auto load_landing_tunnel_point = [this](int landing_point_index) {

                // 降落经度纬度拓展点
                /**
                 *
                 *   降落拓展点位置调整点
                 *
                 *
                 *            *landing_lon/lat_hold
                 *
                 *                                                      +-----------------+
                 *                                                      |                  \
                 *  ----------------------------------------L-----------+                   +
                 *                                          |           |                  /
                 *                                          |           +-----------------+
                 *                                          |
                 *                                          +----landing_lon/lat_ext
                 *
                 *
                 */
                auto distance = this->landing_distances_.at(landing_point_index);
                auto height   = this->landing_heights_.at(landing_point_index);

                double landing_lon_hold = 0.0;
                double landing_lat_hold = 0.0;
                Tools::lonlat_translate(this->platform_location_.lon_,
                                        this->platform_location_.lat_,
                                        -distance,
                                        this->platform_azimuth_,
                                        landing_lon_hold,
                                        landing_lat_hold);
                Location target_landing_loc;
                target_landing_loc.lon_ = landing_lon_hold;
                target_landing_loc.lat_ = landing_lat_hold;
                target_landing_loc.alt_ = height;

                Attitude target_landing_att;
                target_landing_att.roll_ = 0.0;
                target_landing_att.pitch_ = 0.0;
                target_landing_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_landing_loc);
                this->target_attitude_list_.push_back(target_landing_att);
                this->target_mode_list_.push_back(ReturnCarrier);

            };

            // 添加降落引导点
            add_ingres_point();
            // 添加降落航点列表
            for (std::size_t ilp = 0, nlp = this->landing_distances_.size(); ilp < nlp; ++ilp) {
                load_landing_tunnel_point(ilp);
            }

        }
        break;
    }
    case GoAround: {

        // 只有返航过程中才触发复飞
        if (getMode() != ReturnCarrier) {
            error = 3;
            break;
        }
        // 新航向只会在上一步骤是巡航且返航状态下方能切换
        if (isCruising()) {

            // 暂存当前的目标点信息
            auto stash_current_target_locations = this->target_location_list_;
            auto stash_current_target_attitudes = this->target_attitude_list_;
            auto stash_current_target_modes = this->target_mode_list_;

            // 清空待执行任务点列表
            {
                // 复飞属于紧急情况，一定要清理掉前面所有的航路点
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }

            // 加载复飞通道点
            auto load_goaround_tunnel_point = [this](int goaround_point_index) {

                /**
                 *
                 *                                          复飞拓展点
                 *          +-----------------+
                 *          |                  \
                 *  --------+                   +-------------T-----
                 *          |                  /              |
                 *          +-----------------+               +---goaround_lon/lat_ext
                 *
                 *
                 *
                 */
                auto distance = this->goaround_distances_.at(goaround_point_index);
                auto height   = this->goaround_heights_.at(goaround_point_index);
                // 复飞经度纬度拓展点
                double goaround_lon_ext = 0.0;
                double goaround_lat_ext = 0.0;
                Tools::lonlat_translate(this->platform_location_.lon_,
                                        this->platform_location_.lat_,
                                        distance,
                                        this->platform_azimuth_,
                                        goaround_lon_ext,
                                        goaround_lat_ext);
                Location target_goaround_loc;
                target_goaround_loc.lon_ = goaround_lon_ext;
                target_goaround_loc.lat_ = goaround_lat_ext;
                target_goaround_loc.alt_ = height;

                Attitude target_goaround_att;
                target_goaround_att.roll_ = 0.0;
                target_goaround_att.pitch_ = 0.0;
                target_goaround_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_goaround_loc);
                this->target_attitude_list_.push_back(target_goaround_att);
                this->target_mode_list_.push_back(GoAround);

            };

            for (std::size_t igawp = 0, ngawp = this->goaround_distances_.size(); igawp < ngawp; ++igawp) {
                load_goaround_tunnel_point(igawp);
            }

            // 加载复飞前航点信息
            {
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                for (std::size_t i = 0, n = stash_current_target_locations.size(); i < n; ++i) {
                    this->target_location_list_.push_back(stash_current_target_locations.at(i));
                    this->target_attitude_list_.push_back(stash_current_target_attitudes.at(i));
                    this->target_mode_list_.push_back(stash_current_target_modes.at(i));
                }
            }
        }
        break;
    }
    case Loitering:
    case NewHeading:
    {
        // params: longitude, latitude, altitude
        if (params.size() != 3)
        {
            error = 1;
            break;
        }

        // 新航向只会在上一步骤是巡航状态下方能切换
        if (isCruising())
        {
            if (performImmediately) {
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }

            Location target_loc;
            target_loc.lon_ = params.at(0);
            target_loc.lat_ = params.at(1);
            target_loc.alt_ = params.at(2);

            Attitude target_att;
            target_att.roll_ = 0.0;
            target_att.pitch_ = 0.0;
            target_att.yaw_ = 0.0;

            this->target_location_list_.push_back(target_loc);
            this->target_attitude_list_.push_back(target_att);
            this->target_mode_list_.push_back(NewHeading);

        }

        break;
    }
    case NewHeadings:
    {
        // params, longitude, latitude, altitude list
        if (params.size() % 3 != 0)
        {
            error = 1;
            break;
        }

        // 新航向只会在上一步骤是巡航状态下方能切换
        if (isCruising())
        {
            if (performImmediately) {
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }

            for (size_t i = 0; i < params.size(); i += 3)
            {
                Location target_loc;
                target_loc.lon_ = params.at(i);
                target_loc.lat_ = params.at(i + 1);
                target_loc.alt_ = params.at(i + 2);

                Attitude target_att;
                target_att.roll_ = 0.0;
                target_att.pitch_ = 0.0;
                target_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_loc);
                this->target_attitude_list_.push_back(target_att);
                this->target_mode_list_.push_back(NewHeadings);
            }
        }
        break;
    }
    case PolygonHeadings:
    {
        // params, longitude, latitude, altitude list
        if (params.size() % 3 != 0)
        {
            error = 1;
            break;
        }

        // 多边形航线只会在上一步骤是巡航状态下方能切换，且第一个点和最后一个点要验证闭合
        if (isCruising())
        {
            if (performImmediately) {
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }

            // 清理掉缓存的多边形航点列表
            this->clearPolygonHeadings();

            for (size_t i = 0; i < params.size(); i += 3)
            {
                Location target_loc;
                target_loc.lon_ = params.at(i);
                target_loc.lat_ = params.at(i + 1);
                target_loc.alt_ = params.at(i + 2);

                Attitude target_att;
                target_att.roll_ = 0.0;
                target_att.pitch_ = 0.0;
                target_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_loc);
                this->target_attitude_list_.push_back(target_att);
                this->target_mode_list_.push_back(PolygonHeadings);

                if(i != 0){
                    this->stashPolygonHeadings(target_loc,
                                               target_att,
                                               PolygonHeadings);
                }
            }

//            // 验证闭合
//            if (this->target_location_list_.front().lon_ != this->target_location_list_.back().lon_ ||
//                this->target_location_list_.front().lat_ != this->target_location_list_.back().lat_ ||
//                this->target_location_list_.front().alt_ != this->target_location_list_.back().alt_)
//            {
//                // 赋值第一个点到最后一个点
//                Location target_close_loc;
//                target_close_loc.fromLocation(this->target_location_list_.front());
//                this->target_location_list_.push_back(target_close_loc);

//                Attitude target_close_att;
//                target_close_att.fromAttitude(this->target_attitude_list_.front());
//                this->target_attitude_list_.push_back(target_close_att);

//                this->target_mode_list_.push_back(PolygonHeadings);

////                this->stashPolygonHeadings(target_close_loc,
////                                           target_close_att,
////                                           PolygonHeadings);
//            }

        }

        break;
    }
    case ChangePlatformParams:
    {
        // 外部指令不断修改平台位置状态
        // platform_lon0, platform_lat0, platform_alt0, platform_azimuth, platform_speed
        if (params.size() != 5)
        {
            error = 1;
            break;
        }

        this->platform_location_.lon_ = params.at(0);
        this->platform_location_.lat_ = params.at(1);
        this->platform_location_.alt_ = params.at(2);
        this->platform_azimuth_ = params.at(3);

        const auto cnstpi = arma::datum::pi;
        auto speed = params.at(4);
        // 提取平台方向，设定速度作为平台速度
        auto az = this->platform_azimuth_;
        auto angle_dgr = Tools::azimuth2angle(az);
        auto angle_rds = angle_dgr / 180.0 * cnstpi;
        this->platform_velocity_(0) = speed * std::cos(angle_rds);
        this->platform_velocity_(1) = speed * std::sin(angle_rds);
        this->platform_velocity_(2) = 0.0;

        break;
    }
    case ChangePlatformParamsToUpdateCurLocation:
    {
        // 外部指令不断修改平台位置状态
        // platform_lon0, platform_lat0, platform_alt0, platform_azimuth, platform_speed
        if (params.size() != 5)
        {
            error = 1;
            break;
        }

        this->platform_location_.lon_ = params.at(0);
        this->platform_location_.lat_ = params.at(1);
        this->platform_location_.alt_ = params.at(2);
        this->platform_azimuth_ = params.at(3);

        const auto cnstpi = arma::datum::pi;
        auto speed = params.at(4);
        // 提取平台方向，设定速度作为平台速度
        auto az = this->platform_azimuth_;
        auto angle_dgr = Tools::azimuth2angle(az);
        auto angle_rds = angle_dgr / 180.0 * cnstpi;
        this->platform_velocity_(0) = speed * std::cos(angle_rds);
        this->platform_velocity_(1) = speed * std::sin(angle_rds);
        this->platform_velocity_(2) = 0.0;

        if (this->mode_ == AttachedIdle) {
            current_location_ = this->platform_location_;
            current_attitude_.roll_ = 0.0;
            current_attitude_.pitch_ = 0.0;
            current_attitude_.yaw_ = Tools::azimuth2angle(this->platform_azimuth_);
            current_velocity_ = this->platform_velocity_;
        }
    }
    break;
    case AttachedIdle:
    default:
    {
        // do something
        break;
    }
    }

    return error;
}

void CarrierBasedAircraft::adjustVelocity(double distance)
{
    // losHeading1stTargetLocation中已经包含了速度调节相关逻辑，因而注释掉本函数
//    /**
//     if distance_to_next_target < d_slow
//        % 根据距离减速，确保能安全通过
//        desired_speed = V_min + (V_max - V_min) * (distance_to_next_target / d_slow);
//        current_velocity = (current_velocity / norm(current_velocity)) * desired_speed;
//    else
//        % 路径点之间距离足够，保持或加速至最大速度
//        current_velocity = (current_velocity / norm(current_velocity)) * V_max;
//    end
//     */
//    auto desired_speed = 0.0;
//    if (distance < d_slow_)
//    {
//        // 线性减速，最低速度为V_min
//        desired_speed = V_min_ + (V_max_ - V_min_) * distance / d_slow_;
//    }
//    else
//    {
//        if (getMode() == EjectTakeOff) {
//            // 保持最大速度
//            desired_speed = V_tkf_;
//        } else {
//            // 保持最大速度
//            desired_speed = V_max_;
//        }
//    }
//    // 计算新的速度向量
//    current_velocity_ = (current_velocity_ / arma::norm(current_velocity_)) * desired_speed;
}

void CarrierBasedAircraft::losHeading1stTargetLocation(double time_step,
                                                       Location target_location,
                                                       Attitude target_attitude)
{
    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;

    };

    auto debug_vector = [](arma::vec3 v){

        DebugVector dbgv;
        dbgv.load(v);
        std::cout << "";
    };

    auto debug_vector2 = [](arma::vec3 v){

        DebugVector dbgv;
        dbgv.load(v);
        std::cout << "";
    };

    auto target_yaw_correct = [](double tgt_azimuth){
        if (fabs(tgt_azimuth) > 360.0) {
            return 0.0;
        }
        return tgt_azimuth;
    };

    target_attitude.yaw_ = target_yaw_correct(target_attitude.yaw_);

    // 距离目标点还远，还是要继续飞向目标点
    //    Location target_location = target_location_list_[0];
    arma::vec3 target_position;
    target_location.toPosition(current_location_, target_position);
    arma::vec3 current_position;
    current_location_.toPosition(current_location_, current_position);


    // 计算LOS向量
    arma::vec3 los_vector = target_position - current_position;
    arma::vec3 los_direction = los_vector / arma::norm(los_vector);

    // // 使用前瞻距离
    // arma::vec3 look_ahead_position = current_position + 5 * los_direction;
    // // 重新计算
    // los_vector = target_position - look_ahead_position;
    // los_direction = los_vector / arma::norm(los_vector);

    //    auto target_attitude = target_attitude_list_[0];
    debug_vector(los_direction);

    // 计算与目标点距离
    auto d2tgt = arma::norm(los_vector);
    // 计算理想的转弯半径
    auto target_yaw_dgr = target_attitude.yaw_;
    auto target_yaw_rad = d2r(target_yaw_dgr);

    auto current_yaw_dgr = current_attitude_.yaw_;
    current_yaw_dgr = angleDifference(current_yaw_dgr);
    auto current_yaw_rad = d2r(current_attitude_.yaw_);

//    ideal_turn_radius_ =
//        d2tgt * d2tgt / (2 * d2tgt * std::cos(target_yaw_rad - current_yaw_rad));
//    if (ideal_turn_radius_ < approaching_radius_)
//    {
//        ideal_turn_radius_ = approaching_radius_;
//    }

    ideal_turn_radius_ = approaching_radius_;

    // 更新姿态（俯仰角和偏航角）
    auto target_pitch_rad = std::atan2(los_direction(2),
                                       std::sqrt(los_direction(0) * los_direction(0) +
                                                 los_direction(1) * los_direction(1)));
    auto target_pitch_dgr = r2d(target_pitch_rad);

    target_yaw_rad = std::atan2(los_direction(1), los_direction(0));
    target_yaw_dgr = r2d(target_yaw_rad);
    // std::cout << "target yaw dgr: " << target_yaw_dgr;
    // std::cout << " pre yaw dgr: " << pre_target_yaw_dgr_;
    // std::cout << " current yaw dgr: " << current_yaw_dgr << std::endl;
    pre_target_yaw_dgr_ = target_yaw_dgr;
    // 更新姿态
    target_attitude.set(0.0, r2d(target_pitch_rad), target_yaw_dgr);

    // 限制转动速度
    auto delta_pitch_dgr = target_pitch_dgr - current_attitude_.pitch_;
    auto delta_azimuth_dgr = target_yaw_dgr - current_yaw_dgr;

    auto delta_pitch_rad = d2r(delta_pitch_dgr);
    auto delta_azimuth_rad = d2r(delta_azimuth_dgr);
    if (std::abs(delta_pitch_rad) > omega_max_ * time_step)
    {
        delta_pitch_rad = omega_max_ * time_step * delta_pitch_rad / std::abs(delta_pitch_rad);
    }
    bool max_turn = false;
    if (std::abs(delta_azimuth_rad) > omega_max_ * time_step)
    {
        delta_azimuth_rad = omega_max_ * time_step * delta_azimuth_rad / std::abs(delta_azimuth_rad);
        max_turn = true;
    }
    {
        {
            // 校验顺逆时针
            if(!clockwise_init && max_turn){
                clockwise_init = true;
                clockwise = max_turn > 0 ? false : true;
            }
        }
        // double max_turn_radius = 0;
        // if(max_turn){
        //     max_turn_radius = std::pow(V_max_, 2) / fabs(9.8 * std::tan(delta_azimuth_rad));

        // }
        if(max_turn && clockwise_init && d2tgt < loiter_limit_){
            // 进入盘旋判定
            if(d2tgt > 50 && clockwise_lock){
                clockwise_lock = false;
            }
            if(d2tgt < 50 && !clockwise_lock){
                clockwise = !clockwise;
                clockwise_lock = true;
            }
            // clockwise_lock++;
            if(clockwise){
                if(delta_azimuth_rad > 0){
                    delta_azimuth_rad = -delta_azimuth_rad;
                }
            } else {
                if(delta_azimuth_rad < 0){
                    delta_azimuth_rad = -delta_azimuth_rad;
                }
            }
        }
        if(max_turn && clockwise_init){

        }

    }
    // std::cout << " dis: " << d2tgt << " rad: " << delta_azimuth_rad;
    // std::cout << " aft rad: " << delta_azimuth_rad << "\n";
    pre_target_yaw_dgr_ = target_yaw_dgr;

    // std::cout << " delta yaw rad: " << delta_azimuth_rad/* << std::endl*/;
    delta_pitch_dgr = r2d(delta_pitch_rad);
    delta_azimuth_dgr = r2d(delta_azimuth_rad);
    // std::cout << " delta yaw dgr: " << delta_azimuth_dgr << std::endl;
    current_attitude_.pitch_ += delta_pitch_dgr;
    current_attitude_.yaw_   += delta_azimuth_dgr;

    // 减速逻辑：根据与目标距离调整速度
    auto desired_speed = 0.0;
    if (d2tgt < d_slow_)
    {
        // 线性减速，最低速度为V_min
        desired_speed = V_min_ + (V_max_ - V_min_) * d2tgt / d_slow_;
    }
    else
    {
        if (getMode() == LaunchTakeOff) {
            // 保持最大速度
            desired_speed = V_tkf_;
        } else {
            // 保持最大速度
            desired_speed = V_max_;
        }

    }
    // 计算新的速度向量
    if(max_turn){
        desired_speed = V_min_;
    }

    current_yaw_rad = d2r(current_attitude_.yaw_);
    auto current_pitch_rad = d2r(current_attitude_.pitch_);
    arma::vec3 desired_velocity = desired_speed * arma::vec3{std::cos(current_pitch_rad) * std::cos(current_yaw_rad),
                                                             std::cos(current_pitch_rad) * std::sin(current_yaw_rad),
                                                             std::sin(current_pitch_rad)};

    debug_vector2(desired_velocity);

    // 限制加速度
    arma::vec3 velocity_change = desired_velocity - current_velocity_;
//    if (arma::norm(velocity_change) > a_max_ * time_step)
//    {
//        velocity_change = a_max_ * time_step * velocity_change / arma::norm(velocity_change);
//    }
    // 更新速度
//    debug_vector(current_velocity_);
    current_velocity_ += velocity_change;
//    debug_vector(current_velocity_);

    // 更新位置
    current_position += current_velocity_ * time_step;
    // 更新位置到经纬度
    current_location_.fromPosition(current_location_, current_position);
}

bool CarrierBasedAircraft::verifyHeading(double prediction_distance)
{
    // if(finite_cur_ < 3){
    //     finite_[finite_cur_] = prediction_distance;
    //     finite_cur_++;
    //     return true;
    // } else {
    //     finite_[0] = finite_[1];
    //     finite_[1] = finite_[2];
    //     finite_[2] = prediction_distance;
    //     double d0 = finite_[1] - finite_[0];
    //     double d1 = finite_[2] - finite_[1];

    //     double v1 = d0-d1;
    //     // std::cout << " v1: " << v1;
    //     if(finite_cur2_ < 3){
    //         finite2_[finite_cur2_] = v1;
    //         finite_cur2_++;
    //         return true;
    //     } else {
    //         finite2_[0] = finite2_[1];
    //         finite2_[1] = finite2_[2];
    //         finite2_[2] = v1;
    //         double vd0 = finite2_[1] - finite2_[0];
    //         double vd1 = finite2_[2] - finite2_[1];
    //         double v2 = vd0 - vd1;
    //         // std::cout << " v2: " << v2;
    //         return v2 > 0 ? true : false;
    //     }
    // }
    return true;
}

void CarrierBasedAircraft::prepare_loiter(Location loiter_center)
{
    //    loiter_hold_.set(target_location_list_[0], ideal_turn_radius_);
    loiter_hold_.reset(loiter_center,
                       ideal_turn_radius_,
                       5.0 * ideal_turn_radius_);
}

void CarrierBasedAircraft::loiter(double dt)
{
    this->target_location_list_.push_back(loiter_hold_.center_);
    this->target_attitude_list_.push_back(Attitude());
    this->target_mode_list_.push_back(Loitering);

    // this->target_location_list_.push_back(loiter_hold_.center_offset_);
    // this->target_attitude_list_.push_back(Attitude());
    // this->target_mode_list_.push_back(Loitering);
}

void CarrierBasedAircraft::clearPolygonHeadings()
{
    polygon_location_stash_.clear();
    polygon_attitude_stash_.clear();
    polygon_mode_stash_.clear();
}

void CarrierBasedAircraft::stashPolygonHeadings(Location polygon_node_location_stash,
                                                Attitude polygon_node_attitude_stash,
                                                int polygon_node_mode_stash)
{
    polygon_location_stash_.push_back(polygon_node_location_stash);
    polygon_attitude_stash_.push_back(polygon_node_attitude_stash);
    polygon_mode_stash_.push_back(polygon_node_mode_stash);
}

void CarrierBasedAircraft::copyLoadStashedPolygonHeadings()
{
    target_location_list_ = polygon_location_stash_;
    target_attitude_list_ = polygon_attitude_stash_;
    target_mode_list_     = polygon_mode_stash_;
}

bool CarrierBasedAircraft::isCruising() const
{
    return this->cruising_;
}

void CarrierBasedAircraft::setCruising(bool cruising)
{
    this->cruising_ = cruising;
}

double CarrierBasedAircraft::Tools::lonlat_distance(double lon1, double lat1, double lon2, double lat2)
{
    if (fabs(lon1 - lon2) < 1E-8 && fabs(lat1 - lat2) < 1E-8)
    {
        return 0.0; // locations are too close to each other
    }

    double x2 = 0.0;
    double y2 = 0.0;

    // compute the (lon2, lat2) coordinate w.r.t. (lon1, lat1)
    lonlat2xy(lon2, lat2, lon1, lat1, x2, y2);

    auto length = sqrt(x2 * x2 + y2 * y2);

    return length;
}

double CarrierBasedAircraft::Tools::lonlatalt_distance(double lon1, double lat1, double alt1, double lon2, double lat2, double alt2)
{
    auto distance = lonlat_distance(lon1, lat1, lon2, lat2);
    auto delta_alt = alt2 - alt1;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

double CarrierBasedAircraft::Tools::lonlatalt_distance(Location loc1, Location loc2)
{
    auto distance = lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto delta_alt = loc2.alt_ - loc1.alt_;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

void CarrierBasedAircraft::Tools::lonlat2xy(double loni, double lati,
                                            double origin_loni, double origin_lati,
                                            double &x, double &y)
{
//    const double LATLON_TO_CM = 1.113195f;
//    double lati_int = lati * 1e7;
//    double loni_int = loni * 1e7;
//    double origin_loni_int = origin_loni * 1e7;
//    double origin_lati_int = origin_lati * 1e7;
//    x = (lati_int - origin_lati_int) * LATLON_TO_CM / 100.0;
//    y = (loni_int - origin_loni_int) * LATLON_TO_CM * longitude_scale(origin_lati) / 100.0;

    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;

    };

    /**
        function [x, y] = latlon_to_xy(delta_lat, delta_lon, R)
            x = deg2rad(delta_lon) * R * cos(deg2rad(delta_lat));
            y = deg2rad(delta_lat) * R;
        end
     */
    auto R = 6371000.0;
    auto delta_lat = lati - origin_lati;
    auto delta_lon = loni - origin_loni;
    x = d2r(delta_lon) * R * cos(d2r(delta_lat));
    y = d2r(delta_lat) * R;

}

void CarrierBasedAircraft::Tools::xy2lonlat(double x, double y,
                                            double origin_loni, double origin_lati,
                                            double &loni, double &lati)
{
//    const double LATLON_TO_CM = 1.113195f;

//    // dx dy 单位为米 origin_lati、origin_lonti、lati、lonti单位为度
//    double dlati = 0.0;
//    double dloni = 0.0;

//    dlati = x * 100 / LATLON_TO_CM;
//    dloni = y * 100 / LATLON_TO_CM / longitude_scale(origin_lati);
//    lati = (origin_lati * 1.0e7 + dlati) / 1.0e7;
//    loni = (origin_loni * 1.0e7 + dloni) / 1.0e7;

    auto r2d = [](double rad){
        const auto pi = arma::datum::pi;
        return rad / pi * 180.0;
    };

    auto d2r = [](double dgr){
        const auto pi = arma::datum::pi;
        return dgr * pi / 180.0;
    };

    /**
        function [lat, lon] = xy_to_latlon(x, y, initial_lat, initial_lon, R)
            lat = initial_lat + rad2deg(y / R);
            lon = initial_lon + rad2deg(x / (R * cos(deg2rad(initial_lat))));
        end
     */
    auto R = 6371000.0;
    lati = origin_lati + r2d(y / R);
    loni = origin_loni + r2d(x / (R * cos(d2r(origin_lati))));

}

void CarrierBasedAircraft::Tools::lonlat_translate(const double lonref,
                                                   const double latref,
                                                   const double transdist,
                                                   const double direction,
                                                   double &lon,
                                                   double &lat)
{

    auto angle = azimuth2angle(direction);
    auto angle_rad = angle / 180.0 * arma::datum::pi;

    // unit directional complex
    double ux = transdist * std::cos(angle_rad);
    double uy = transdist * std::sin(angle_rad);

    xy2lonlat(ux, uy, lonref, latref, lon, lat);

    return;
}

void CarrierBasedAircraft::Tools::lonlat_rotate(const double lonref,
                                                const double latref,
                                                const double lon,
                                                const double lat,
                                                const double theta,
                                                double &lonr,
                                                double &latr)
{
    auto rotate_theta_3d = [](arma::vec3 n, double theta) -> arma::mat33{
        // references: google report with ID: ADA484864
        const double& n1 = n(0);
        const double& n2 = n(1);
        const double& n3 = n(2);
        arma::mat33 ncross;
        ncross << 0.0 << -n3 <<  n2 << arma::endr
               << n3  << 0.0 << -n1 << arma::endr
               << -n2 <<  n1 << 0.0 << arma::endr;
        const arma::mat33 part1 = (1 - cos(theta)) * n * n.t();
        const arma::mat33 part2 = cos(theta) * arma::eye(3, 3);
        const arma::mat33 part3 = sin(theta) * ncross;
        return part1 + part2 + part3;
    };

    auto rotate_theta_2d = [&rotate_theta_3d](arma::vec2 v0, double theta) -> arma::vec2{
        arma::vec3 n = {0,0,1};
        arma::mat33 rot = rotate_theta_3d(n, theta);
        arma::vec3 vorig = {v0(0), v0(1), 0};
        arma::vec3 vrot = rot * vorig;
        arma::vec2 vres = {vrot(0), vrot(1)};
        return vres;
    };

    if (fabs(lonref - lon) < 1E-12 && fabs(latref - lat) < 1E-12) {
        return;
    }

    double x = 0.0;
    double y = 0.0;
    lonlat2xy(lon, lat, lonref, latref, x, y);

    arma::vec2 xy = rotate_theta_2d(arma::vec2({x, y}), theta / 180.0 * arma::datum::pi);

    // xy to lonlat
    xy2lonlat(xy(0), xy(1), lonref, latref, lonr, latr);
}

double CarrierBasedAircraft::Tools::azimuth2angle(double azimuth_dgr)
{
    const auto cnstpi = arma::datum::pi;

    // 确保方位角在0~360范围内
    if (azimuth_dgr < 0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
        azimuth_dgr += 360.0;
    }
    if (azimuth_dgr > 360.0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
    }

    // 将方位角从度转换为弧度
    double radians = azimuth_dgr * cnstpi / 180.0;
    // 计算从x轴正方向到点的连线的角度
    double angle = cnstpi / 2.0 - radians; // 从正北到正东的角度
    // 确保角度在-π到π之间
    if (angle < -cnstpi)
    {
        angle += 2 * cnstpi;
    }
    if (angle > cnstpi)
    {
        angle -= 2 * cnstpi;
    }
    return angle * (180.0 / cnstpi); // 转换为度
}

double CarrierBasedAircraft::Tools::angle2azimuth(double angle_dgr)
{
    const auto cnstpi = arma::datum::pi;
    // 将坐标角从度转换为弧度
    double radians = angle_dgr * cnstpi / 180.0;
    if (radians < -cnstpi)
    {
        radians += 2 * cnstpi;
    }
    if (radians > cnstpi)
    {
        radians -= 2 * cnstpi;
    }
    auto azimuth = cnstpi / 2.0 - radians;

    auto azimuth_dgr = azimuth * (180.0 / cnstpi); // 转换为度

    if (azimuth_dgr < 0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
        azimuth_dgr += 360.0;
    }
    if (azimuth_dgr > 360.0)
    {
        azimuth_dgr = std::fmod(azimuth_dgr, 360.0);
    }

    return azimuth_dgr;
}

double CarrierBasedAircraft::Tools::longitude_scale(double lat)
{
    auto data_limit = [](double d, double v1, double v2)
    {
        if (d < v1)
        {
            return v1;
        }
        else if (d > v2)
        {
            return v2;
        }
        else
        {
            return d;
        }
    };
    //    double y;
    //    y=cos(lat/57.3);
    //    if(y<0.01) y=0.01;
    //    return y;

    static const double DEG2RAD = 0.01745329251994329576923690768489;
    auto scale = cos(lat * DEG2RAD);
    const double llimit = 0.01000000000;
    const double ulimit = 1.00000000000;
    return data_limit(scale, llimit, ulimit);
}

double CarrierBasedAircraft::Location::distance(const Location &loc1, const Location &loc2)
{
    auto dist = Tools::lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto altd = fabs(loc1.alt_ - loc2.alt_);
    return std::sqrt(dist * dist + altd * altd);
}

bool CarrierBasedAircraft::Location::appoxVicinity(const Location &loc1,
                                                   const Location &loc2,
                                                   double epsilon)
{
    if (fabs(epsilon) > 1E-6)
    {
        epsilon = 1E-6;
    }
    return Location::distance(loc1, loc2) < fabs(epsilon);
}
