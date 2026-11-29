#include "EVTOLSimple.h"

EVTOLSimple::EVTOLSimple()
{
}

void EVTOLSimple::init(double V_max,
                       double V_min,
                       double V_tkf,
                       double V_lnd,
                       double a_max,
                       double omega_max,
                       double d_slow,
                       double h_slow)
{
    V_max_ = V_max;
    V_min_ = V_min;

    if (V_tkf < V_min)
    {
        V_tkf = V_min;
    }
    V_tkf_ = V_tkf;

    if (V_lnd < V_min)
    {
        V_lnd = V_min;
    }
    V_lnd_ = V_lnd;

    a_max_ = a_max;
    omega_max_ = omega_max;
    d_slow_ = d_slow;
    h_slow_ = h_slow;
}

void EVTOLSimple::step(double time_step,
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
    switch (ntargets)
    {
    case 0:
    {
        if (this->mode_ == AttachedIdle) {
            current_location_ = this->platform_location_;
            current_attitude_.roll_ = 0.0;
            current_attitude_.pitch_ = 0.0;
            current_attitude_.yaw_ = 0.0;
        }
        else if (getMode() != ReturnPlatform)
        {
            if (getMode() == PolygonHeadings) {
                // 再次运行
                copyLoadStashedPolygonHeadings();
            } else {
                // 运行盘旋状态
                do_hover();
                // 切换当前状态为盘旋状态
                setMode(Hover);
            }
        }
        else // 运行模式为ReturnPlatform
        {
            if (isHovering()) {
                current_velocity_ = {0.0,0.0,0.0};
                break;
            }

            auto lonlatdist = Tools::lonlat_distance(current_location_.lon_,
                                                     current_location_.lat_,
                                                     this->platform_location_.lon_,
                                                     this->platform_location_.lat_);
            auto distance = Tools::lonlatalt_distance(current_location_,
                                                      this->platform_location_);
            auto hgt_diff = current_location_.alt_ - this->platform_location_.alt_;

            if (distance > 10.0 && lonlatdist > 10.0) {
                // 返航情况
                Attitude att(0.0, 0.0, 0.0);
                losHeading1stTargetLocation(time_step,
                                            this->platform_location_,
                                            att);
                setMode(ReturnPlatform);

                // 根据距离切换速度向量
                adjustVelocity(distance);

            } else {

                if (fabs(hgt_diff) > approaching_altitude) {
                    const auto downward = -1.0;
                    heightTargetLocation(time_step, downward, this->platform_location_);
                    setMode(ReturnPlatform);
                    setToSailOut(false);
                }
            }

            if (distance < approaching_vicinity_distance_ && hgt_diff < approaching_altitude)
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
        // 只有一个目标点，如果目标点是起飞点，此时应该位于当前位置点正上方
        auto tgt_mode = this->target_mode_list_[0];
        if (tgt_mode == VerticalTakeOff) {

            // 如果悬停状态，此时速度拉停
            if (isHovering()) {
                current_velocity_ = {0.0,0.0,0.0};
                break;
            }

            auto hgt_diff = current_location_.alt_ - target_location_list_[0].alt_;
            if (fabs(hgt_diff) > approaching_altitude) {
                const auto upward = 1.0;
                heightTargetLocation(time_step, upward, target_location_list_[0]);
                setMode(target_mode_list_[0]);
            } else {
                // 停止垂直起降阶段，此时设定位悬停状态，准备接受其他指令
                setMode(Hover);
                setToSailOut(true);
            }
            break;
        }

        if (isHovering()) {
            current_velocity_ = {0.0,0.0,0.0};
            break;
        }


        // 只有一个目标点，根据距离目标点距离判断动作
        // 如果距离过小则认为到达目标点，此时可以删除目标点后做盘旋动作
        // 如果距离过大则认为需要调整航向和高度，继续飞向目标点
        auto distance = Tools::lonlatalt_distance(current_location_,
                                                  target_location_list_[0]);

        // 只有一个点的话逼近一点
        if (distance > approaching_radius_ratio_ * approaching_radius_ / 12)
        {
            losHeading1stTargetLocation(time_step,
                                        target_location_list_[0],
                                        target_attitude_list_[0]);
            setMode(target_mode_list_[0]);
            // 根据距离切换速度向量
            adjustVelocity(distance);
        } else {
            // 准备清理掉第一个目标点
            // 因为只剩下一个目标点，此时需要将目标点参数加载到盘旋状态
            // 准备切换到盘旋状态
            if (getMode() != ReturnPlatform)
            {
                if(!use_loiter_){
                   prepare_hover(target_location_list_[0]);
                } else {
                    prepare_loiter(target_location_list_[0]);
                }
            }

            // 已经过于接近目标航点，此时删除目标点
            target_location_list_.erase(target_location_list_.begin());
            target_attitude_list_.erase(target_attitude_list_.begin());
            target_mode_list_.erase(target_mode_list_.begin());

            if (getMode() != ReturnPlatform && getMode() != PolygonHeadings)
            {
                if(!use_loiter_){
                    // 运行盘旋状态
                    do_hover();
                    // 切换当前状态为盘旋状态
                    setMode(Hover);
                } else {
                    loiter(time_step);
                    setMode(Loitering);
                }

            }
        }
        break;
    }
    default:  // more than 1
    {
        if (isHovering()) {
            current_velocity_ = {0.0,0.0,0.0};
            break;
        }
        // 一次性输入多个航点序列
        auto tgt_mode = this->target_mode_list_[0];
        if (tgt_mode == VerticalTakeOff) {
            auto hgt_diff = current_location_.alt_ - target_location_list_[0].alt_;
            if (fabs(hgt_diff) > approaching_altitude) {
                const auto upward = 1.0;
                heightTargetLocation(time_step, upward, target_location_list_[0]);
                setMode(target_mode_list_[0]);
            } else {
                // 停止垂直起降阶段，此时设定位悬停状态，准备接受其他指令
                setMode(Hover);
                setToSailOut(true);
                // 进入下一航点
                target_location_list_.erase(target_location_list_.begin());
                target_attitude_list_.erase(target_attitude_list_.begin());
                target_mode_list_.erase(target_mode_list_.begin());
            }
            break;
        }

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

double EVTOLSimple::get_speed()
{
    return arma::norm(this->current_velocity_);
}

int EVTOLSimple::getMode() const
{
    return mode_;
}

void EVTOLSimple::setMode(int mode)
{
    this->mode_ = mode;
}

void EVTOLSimple::resetMode(double platform_lon0,
                            double platform_lat0,
                            double platform_alt0)
{
    this->mode_ = AttachedIdle;
    this->location0_.set(platform_lon0, platform_lat0, platform_alt0);
    this->current_location_.set(platform_lon0, platform_lat0, platform_alt0);
    this->current_velocity_ = {0.0, 0.0, 0.0};
    this->target_location_list_.clear();
    this->target_attitude_list_.clear();
    this->platform_location_.set(platform_lon0, platform_lat0, platform_alt0);

}

void EVTOLSimple::stopAndResetMode()
{
    resetMode(this->platform_location_.lon_,
              this->platform_location_.lat_,
              this->platform_location_.alt_);
}

int EVTOLSimple::shiftMode(int mode,
                           const std::vector<double> &params,
                           bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);

    auto error = 0;

    use_loiter_ = false; // 不使用8字盘旋
    switch (mode)
    {
    case VerticalTakeOff:
    {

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
                 *
                 *   垂直起飞拓展点
                 *          +-----------------+
                 *          |                  \
                 *  --------+       *          +
                 *          |       |          /
                 *          +-------|---------+
                 *                  |
                 *                  |
                 *                  |
                 *                  takeoff_lon/lat_ext
                 *
                 *
                 */
                // 起飞经度纬度拓展点
                Location target_takeoff_loc;
                if (params.size() < 3){
                    this->takeoff_landing_extension_height_ = 100;
                } else {
                    this->platform_location_.lon_ = params[0];
                    this->platform_location_.lat_ = params[1];
                    this->takeoff_landing_extension_height_ = params[2];
                    this->platform_location_.alt_ = 0.0;
                }
                target_takeoff_loc.lon_ = this->platform_location_.lon_;
                target_takeoff_loc.lat_ = this->platform_location_.lat_;
                target_takeoff_loc.alt_ = this->platform_location_.alt_ + this->takeoff_landing_extension_height_;

                Attitude target_takeoff_att;
                target_takeoff_att.roll_ = 0.0;
                target_takeoff_att.pitch_ = 0.0;
                target_takeoff_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_takeoff_loc);
                this->target_attitude_list_.push_back(target_takeoff_att);
                this->current_location_ = this->platform_location_;
                this->target_mode_list_.push_back(VerticalTakeOff);
            }

//            // 切换到起飞模式
//            this->setCruising(true);
        }
        break;
    }
    case ReturnPlatform:
    {
        /**
         *
         * 返航可以不指定参数，全靠平台位置指引返航过程
         *
         */

        if (!isCruising())
        {
//            if (getMode() == VerticalTakeOff) {

//            } else {
//                // 尚未出航，可以直接返回落地
//                this->setMode(ReturnPlatform);
//                break;
//            }

            // 如果不是巡航中，且处于起飞状态，此时触发返航条件时，直接开始下降
            // 清理掉所有的航点后，设定为返航模式
            std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
            this->target_location_list_.clear();
            this->target_attitude_list_.clear();
            this->target_mode_list_.clear();
            this->setMode(ReturnPlatform);
            break;

        } else { // 返回降落点只会在上一步骤是巡航状态下方能切换
            if (performImmediately) {
                // 清空待执行任务点列表
                std::lock_guard<std::mutex> lock(immediate_wps_clear_mutex_);
                this->target_location_list_.clear();
                this->target_attitude_list_.clear();
                this->target_mode_list_.clear();
            }
            auto add_ingres_point = [this](double height_diff){

                Location target_landing_loc;
                target_landing_loc.lon_ = this->platform_location_.lon_;
                target_landing_loc.lat_ = this->platform_location_.lat_;
                target_landing_loc.alt_ = this->platform_location_.alt_ + height_diff;

                Attitude target_landing_att;
                target_landing_att.roll_ = 0.0;
                target_landing_att.pitch_ = 0.0;
                target_landing_att.yaw_ = 0.0;

                this->target_location_list_.push_back(target_landing_loc);
                this->target_attitude_list_.push_back(target_landing_att);
                this->target_mode_list_.push_back(ReturnPlatform);

            };

            if (isHovering()) {
                do_resume();
            }


            // 添加降落引导点
            add_ingres_point(this->takeoff_landing_extension_height_);
            // 最后一个航点看平台，因而不用设定最后平台点作为降落点
            add_ingres_point(this->takeoff_landing_extension_height_ * 0.5);

        }
        break;
    }
    case Hover: {
        // 新航向只会在上一步骤是巡航状态下方能切换
        do_hover();
    }
    break;
    case Resume: {
        // 新航向只会在上一步骤是巡航状态下方能切换
        do_resume();
    }
    break;
    case NewHeading:
    {
        // params, longitude, latitude, altitude
        if (params.size() < 3)
        {
            error = 1;
            break;
        }

        if (getMode() != VerticalTakeOff && toSailOut()) {
            setCruising(true);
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

            if(params.size() > 3){
                use_loiter_ = fabs(params.at(3)) < 1e-3 ? false : true;
            } else {
                use_loiter_ = false; // 不使用8字盘旋
            }
            do_resume();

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

        if (getMode() != VerticalTakeOff && toSailOut()) {
            setCruising(true);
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

            do_resume();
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

        if (getMode() != VerticalTakeOff && toSailOut()) {
            setCruising(true);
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

                this->stashPolygonHeadings(target_loc,
                                           target_att,
                                           PolygonHeadings);
            }

            do_resume();
        }

        break;
    }
    case ChangePlatformParams:
    {
        // 外部指令不断修改平台位置状态
        // platform_lon0, platform_lat0, platform_alt0, platform_azimuth, platform_speed
        if (params.size() < 5)
        {
            error = 1;
            break;
        }
        this->platform_location_.lon_ = params.at(0);
        this->platform_location_.lat_ = params.at(1);
        this->platform_location_.alt_ = params.at(2);
        break;
    }
    case SetWind:
    {
        if (params.size() < 2) {
            error = 1;
            break;
        }
        double ws = params.at(0);
        double wd = params.at(1);
        set_wind(ws, wd);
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

void EVTOLSimple::append_polygon_waypoint(double lon, double lat, double alt)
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

void EVTOLSimple::adjustVelocity(double distance)
{

}

void EVTOLSimple::setApproaching_altitude(double newApproaching_altitude)
{
    approaching_altitude = newApproaching_altitude;
}

void EVTOLSimple::set_wind(double speed_mps, double dir_deg)
{
    if(speed_mps < 0) return;
    if(speed_mps > 100) speed_mps = 100;
    wind_speed_mps_ = speed_mps;
    wind_dir_deg_ = dir_deg;
}
void EVTOLSimple::heightTargetLocation(double time_step,
                                       double up_down_direction,
                                       Location target_location)
{
    arma::vec3 target_position;
    target_location.toPosition(current_location_, target_position);
    arma::vec3 current_position;
    current_location_.toPosition(current_location_, current_position);

    // 计算LOS向量
    arma::vec3 los_vector = target_position - current_position;
    // 计算与目标点距离
    auto h2tgt = arma::norm(los_vector);

    auto desired_speed = 0.0;
    if (h2tgt < h_slow_)
    {
        // 线性减速，最低速度为V_min
        desired_speed = V_vtol_min_ + (V_vtol_max_ - V_vtol_min_) * h2tgt / h_slow_;
    }
    else
    {
        desired_speed = V_vtol_max_;
    }

    arma::vec3 desired_velocity = desired_speed * arma::vec3{0.0,0.0, up_down_direction * 1.0};

    // 限制加速度
    arma::vec3 velocity_change = desired_velocity - current_velocity_;

    // 更新速度
    //    debug_vector(current_velocity_);
    current_velocity_ += velocity_change;

    // 更新位置
    current_position += current_velocity_ * time_step;
    // 更新位置到经纬度
    current_location_.fromPosition(current_location_, current_position);
}

void EVTOLSimple::losHeading1stTargetLocation(double time_step,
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

    //    auto target_attitude = target_attitude_list_[0];
    debug_vector(los_direction);

    // 计算与目标点距离
    auto d2tgt = arma::norm(los_vector);
    // 计算理想的转弯半径
    auto target_yaw_dgr = target_attitude.yaw_;
    auto target_yaw_rad = d2r(target_yaw_dgr);

    auto current_yaw_dgr = current_attitude_.yaw_;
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

    {
        if(fabs(target_yaw_dgr - pre_target_yaw_dgr_) > 270){
            if(target_yaw_dgr < 0){
                target_yaw_dgr += 360;
            } else {
                target_yaw_dgr -= 360;
            }
        }
    }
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
    if (std::abs(delta_azimuth_rad) > omega_max_ * time_step)
    {
        delta_azimuth_rad = omega_max_ * time_step * delta_azimuth_rad / std::abs(delta_azimuth_rad);
    }

    delta_pitch_dgr = r2d(delta_pitch_rad);
    delta_azimuth_dgr = r2d(delta_azimuth_rad);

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
        if (getMode() == VerticalTakeOff) {
            // 保持最大速度
            desired_speed = V_tkf_;
        } else {
            // 保持最大速度
            desired_speed = V_max_;
        }

    }
    // 计算新的速度向量

    current_yaw_rad = d2r(current_attitude_.yaw_);
    auto current_pitch_rad = d2r(current_attitude_.pitch_);
    arma::vec3 desired_velocity = desired_speed * arma::vec3{std::cos(current_pitch_rad) * std::cos(current_yaw_rad),
                                                             std::cos(current_pitch_rad) * std::sin(current_yaw_rad),
                                                             std::sin(current_pitch_rad)};

    debug_vector2(desired_velocity);

    // 风场影响：按方位角（北为0度，顺时针）计算水平风速分量
    {
        const auto pi = arma::datum::pi;
        double angle_dgr = Tools::azimuth2angle(wind_dir_deg_);
        double angle_rad = angle_dgr * pi / 180.0;
        arma::vec3 wind_vec = wind_speed_mps_ * arma::vec3{std::cos(angle_rad), std::sin(angle_rad), 0.0};
        desired_velocity += wind_vec;
    }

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

void EVTOLSimple::prepare_hover(Location loiter_center)
{

}

void EVTOLSimple::do_hover()
{
    setHovering(true);
}

void EVTOLSimple::do_resume()
{
    setHovering(false);
}

void EVTOLSimple::prepare_loiter(Location loiter_center)
{
    loiter_hold_.reset(loiter_center,
                       ideal_turn_radius_,
                       5.0 * ideal_turn_radius_);
}

void EVTOLSimple::loiter(double dt)
{
    this->target_location_list_.push_back(loiter_hold_.center_offset_);
    this->target_attitude_list_.push_back(Attitude());
    this->target_mode_list_.push_back(Loitering);

    this->target_location_list_.push_back(loiter_hold_.center_);
    this->target_attitude_list_.push_back(Attitude());
    this->target_mode_list_.push_back(Loitering);
}

void EVTOLSimple::clearPolygonHeadings()
{
    polygon_location_stash_.clear();
    polygon_attitude_stash_.clear();
    polygon_mode_stash_.clear();
}

void EVTOLSimple::stashPolygonHeadings(Location polygon_node_location_stash,
                                       Attitude polygon_node_attitude_stash,
                                       int polygon_node_mode_stash)
{
    polygon_location_stash_.push_back(polygon_node_location_stash);
    polygon_attitude_stash_.push_back(polygon_node_attitude_stash);
    polygon_mode_stash_.push_back(polygon_node_mode_stash);
}

void EVTOLSimple::copyLoadStashedPolygonHeadings()
{
    target_location_list_ = polygon_location_stash_;
    target_attitude_list_ = polygon_attitude_stash_;
    target_mode_list_     = polygon_mode_stash_;
}

bool EVTOLSimple::isCruising() const
{
    return this->cruising_ && (this->getMode() != VerticalTakeOff);
}

void EVTOLSimple::setCruising(bool cruising)
{
    this->cruising_ = cruising;
}

bool EVTOLSimple::isHovering() const
{
    return this->hovering_;
}

void EVTOLSimple::setHovering(bool hovering)
{
    std::lock_guard<std::mutex> lock(hovering_mutex_);
    this->hovering_ = hovering;
}

bool EVTOLSimple::toSailOut() const
{
    return toSailOut_;
}

void EVTOLSimple::setToSailOut(bool newToSailOut)
{
    std::lock_guard<std::mutex> lock(to_sail_out_mutex_);
    toSailOut_ = newToSailOut;
}

double EVTOLSimple::Tools::lonlat_distance(double lon1, double lat1, double lon2, double lat2)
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

double EVTOLSimple::Tools::lonlatalt_distance(double lon1, double lat1, double alt1, double lon2, double lat2, double alt2)
{
    auto distance = lonlat_distance(lon1, lat1, lon2, lat2);
    auto delta_alt = alt2 - alt1;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

double EVTOLSimple::Tools::lonlatalt_distance(Location loc1, Location loc2)
{
    auto distance = lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto delta_alt = loc2.alt_ - loc1.alt_;

    return sqrt(distance * distance + delta_alt * delta_alt);
}

void EVTOLSimple::Tools::lonlat2xy(double loni, double lati,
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

void EVTOLSimple::Tools::xy2lonlat(double x, double y,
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

void EVTOLSimple::Tools::lonlat_translate(const double lonref,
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

void EVTOLSimple::Tools::lonlat_rotate(const double lonref,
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

double EVTOLSimple::Tools::azimuth2angle(double azimuth_dgr)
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

double EVTOLSimple::Tools::angle2azimuth(double angle_dgr)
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

double EVTOLSimple::Tools::longitude_scale(double lat)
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

double EVTOLSimple::Location::distance(const Location &loc1, const Location &loc2)
{
    auto dist = Tools::lonlat_distance(loc1.lon_, loc1.lat_, loc2.lon_, loc2.lat_);
    auto altd = fabs(loc1.alt_ - loc2.alt_);
    return std::sqrt(dist * dist + altd * altd);
}

bool EVTOLSimple::Location::appoxVicinity(const Location &loc1,
                                          const Location &loc2,
                                          double epsilon)
{
    if (fabs(epsilon) > 1E-6)
    {
        epsilon = 1E-6;
    }
    return Location::distance(loc1, loc2) < fabs(epsilon);
}
