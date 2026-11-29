#include "MissileProNav.h"

msslprnv::MissileProNav::MissileProNav() {}

msslprnv::MissileProNav::~MissileProNav() {}

void msslprnv::MissileProNav::configure_missile(std::string missile_name,
                                                double missile_max_speed,
                                                double missile_max_acceleration,
                                                double missile_params_max_thrust,
                                                double missile_params_burn_time,
                                                double missile_params_fuel_mass,
                                                double missile_params_total_mass,
                                                double missile_params_drag_coefficient,
                                                double missile_params_cross_section_area,
                                                double missile_params_lift_coefficient,
                                                double missile_params_wing_area)
{
    // set parameters
    m_missile_configs.missile_name = missile_name;
    m_missile_configs.missile_max_speed = missile_max_speed;
    m_missile_configs.missile_max_acceleration = missile_max_acceleration;
    m_missile_configs.missile_params_max_thrust = missile_params_max_thrust;
    m_missile_configs.missile_params_burn_time = missile_params_burn_time;
    m_missile_configs.missile_params_fuel_mass = missile_params_fuel_mass;
    m_missile_configs.missile_params_total_mass = missile_params_total_mass;
    m_missile_configs.missile_params_drag_coefficient =
        missile_params_drag_coefficient;
    m_missile_configs.missile_params_cross_section_area =
        missile_params_cross_section_area;
    m_missile_configs.missile_params_lift_coefficient =
        missile_params_lift_coefficient;
    m_missile_configs.missile_params_wing_area = missile_params_wing_area;

    m_missile_state.total_mass = missile_params_total_mass;
}

void msslprnv::MissileProNav::configure_target(double target_max_speed,
                                               double target_min_speed)
{
    m_target_configs.target_max_speed = target_max_speed;
    m_target_configs.target_min_speed = target_min_speed;
}

void msslprnv::MissileProNav::set_missile_initial_state(double launch_longitude,
                                                        double launch_latitude,
                                                        double launch_altitude)
{
    // set initial state
    double mssl_e, mssl_n, mssl_u;
    Tools::geodetic2enu(launch_latitude, launch_longitude, launch_altitude,
                        launch_latitude, launch_longitude, launch_altitude,
                        mssl_e, mssl_n, mssl_u);
    this->m_missile_state.position(0) = mssl_e;
    this->m_missile_state.position(1) = mssl_n;
    this->m_missile_state.position(2) = mssl_u;

    this->m_missile_state.longitude0 = launch_longitude;
    this->m_missile_state.latitude0 = launch_latitude;
    this->m_missile_state.altitude0 = launch_altitude;

    this->m_missile_state.roll_angle = 0.0;
    this->m_missile_state.pitch_angle = 0.0;
    this->m_missile_state.yaw_angle = 0.0;

    // set initial velocity
    this->m_missile_state.velocity(0) = 0;
    this->m_missile_state.velocity(1) = 0;
    this->m_missile_state.velocity(2) = 0;

    set_target_initial_state(this->m_target_state.current_longitude,
                             this->m_target_state.current_latitude,
                             this->m_target_state.current_altitude,
                             launch_longitude,
                             launch_latitude,
                             launch_altitude);

    set_missile_initialized();
}

void msslprnv::MissileProNav::set_target_initial_state(double longitude0,
                                                       double latitude0,
                                                       double altitude0,
                                                       double launch_longitude,
                                                       double launch_latitude,
                                                       double launch_altitude)
{
    double mssl_e, mssl_n, mssl_u, tgt_e, tgt_n, tgt_u;
    Tools::geodetic2enu(launch_latitude, launch_longitude, launch_altitude,
                        launch_latitude, launch_longitude, launch_altitude,
                        mssl_e, mssl_n, mssl_u);
    Tools::geodetic2enu(latitude0, longitude0, altitude0,
                        launch_latitude, launch_longitude, launch_altitude,
                        tgt_e, tgt_n, tgt_u);

    double offset_e = tgt_e - mssl_e;
    double offset_n = tgt_n - mssl_n;
    double offset_u = tgt_u - mssl_u;

    this->m_target_state.longitude0 = longitude0;
    this->m_target_state.latitude0 = latitude0;
    this->m_target_state.altitude0 = altitude0;

    this->m_target_state.current_longitude = longitude0;
    this->m_target_state.current_latitude = latitude0;
    this->m_target_state.current_altitude = altitude0;

    // set initial state
    this->m_target_state.position(0) = offset_e;
    this->m_target_state.position(1) = offset_n;
    this->m_target_state.position(2) = offset_u;
    // set initial velocity
    this->m_target_state.velocity(0) = 0.0;
    this->m_target_state.velocity(1) = 0.0;
    this->m_target_state.velocity(2) = 0.0;

    set_target_initially_magazined();
}

void msslprnv::MissileProNav::update_target_state(double dt,
                                                  double tgt_longitude,
                                                  double tgt_latitude,
                                                  double tgt_altitude)
{
    this->m_target_state.current_longitude = tgt_longitude;
    this->m_target_state.current_latitude = tgt_latitude;
    this->m_target_state.current_altitude = tgt_altitude;

    double prv_tgt_e, prv_tgt_n, prv_tgt_u;
    Tools::geodetic2enu(this->m_target_state.prev_latitude,
                        this->m_target_state.prev_longitude,
                        this->m_target_state.prev_altitude,
                        m_missile_state.latitude0,
                        m_missile_state.longitude0,
                        m_missile_state.altitude0,
                        prv_tgt_e,
                        prv_tgt_n,
                        prv_tgt_u);

    double tgt_e, tgt_n, tgt_u;
    Tools::geodetic2enu(tgt_latitude,
                        tgt_longitude,
                        tgt_altitude,
                        m_missile_state.latitude0,
                        m_missile_state.longitude0,
                        m_missile_state.altitude0,
                        tgt_e,
                        tgt_n,
                        tgt_u);

    this->m_target_state.prev_longitude = tgt_longitude;
    this->m_target_state.prev_latitude = tgt_latitude;
    this->m_target_state.prev_altitude = tgt_altitude;

    // 更新目标位置

    this->m_target_state.position(0) = tgt_e;
    this->m_target_state.position(1) = tgt_n;
    this->m_target_state.position(2) = tgt_u;

    if (dt < 1e-12)
    {
        dt = 0.001;
    }

    double velocity_e = (tgt_e - prv_tgt_e) / dt;
    double velocity_n = (tgt_n - prv_tgt_n) / dt;
    double velocity_u = (tgt_u - prv_tgt_u) / dt;

    this->m_target_state.velocity(0) = velocity_e;
    this->m_target_state.velocity(1) = velocity_n;
    this->m_target_state.velocity(2) = velocity_u;
}

void msslprnv::MissileProNav::step(double dt,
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

    // % 更新导弹状态
    if (m_missile_state.mode == WorkingMode::AttachedIdle)
    {
        lon = m_missile_state.longitude0;
        lat = m_missile_state.latitude0;
        hgt = m_missile_state.altitude0;
        roll = m_missile_state.roll_angle;
        pitch = m_missile_state.pitch_angle;
        yaw = m_missile_state.yaw_angle;
        return;
    }

    if (m_missile_state.mode == WorkingMode::Impact ||
        m_missile_state.mode == WorkingMode::SelfDestroy) {
        // 如果打击成功此时刷新的状态是最后的弹状态

        Tools::enu2geodetic(m_missile_state.position(0),
                            m_missile_state.position(1),
                            m_missile_state.position(2),
                            m_missile_state.latitude0,
                            m_missile_state.longitude0,
                            m_missile_state.altitude0,
                            lat, lon, hgt);

        ref = 0;

        // 使用速度计算航向角
        roll = m_missile_state.roll_angle / arma::datum::pi * 180;
        pitch = m_missile_state.pitch_angle / arma::datum::pi * 180;
        yaw = m_missile_state.yaw_angle / arma::datum::pi * 180;
        azimuth = yaw;

        // 打击击中后直接返回
        return;

    }

    DebugVector dbgvct;

    // % 更新导弹状态
    m_missile_state.t += dt;

    // % 更新导弹位置
    arma::vec3 missile_position = m_missile_state.position;
    arma::vec3 missile_velocity = m_missile_state.velocity;

    // % 计算导弹与目标之间的距离
    // distance_to_target = norm(missile_position - target_position);
    // miss_distance(step) = distance_to_target;
    // auto distance_to_target =
    //     arma::norm(m_missile_state.position - m_target_state.position);

    auto distance_to_target = distance_point_to_linesegment(m_missile_state.preposition, m_missile_state.position, m_target_state.position);


    /**
     % 计算地理距离
     *   [lat_missile, lon_missile, alt_missile] =
     enu2geodetic(missile_position(1),
     *                                               missile_position(2),
     missile_position(3), launch_latitude, launch_longitude,
     *                                              launch_altitude);
     *   [lat_target, lon_target, alt_target] = enu2geodetic(target_position(1),
     target_position(2), target_position(3),
     *                                              launch_latitude,
     launch_longitude, launch_altitude);
     *   geo_distance(step) = haversine_distance(lat_missile, lon_missile,
     lat_target, lon_target); %Haversine distance function
     *
     */

    double lat_missile, lon_missile, alt_missile;
    Tools::enu2geodetic(missile_position(0), missile_position(1),
                        missile_position(2), m_missile_state.latitude0,
                        m_missile_state.longitude0, m_missile_state.altitude0,
                        lat_missile, lon_missile, alt_missile);

    double lat_target, lon_target, alt_target;
    Tools::enu2geodetic(m_target_state.position(0), m_target_state.position(1),
                        m_target_state.position(2), m_missile_state.latitude0,
                        m_missile_state.longitude0, m_missile_state.altitude0,
                        lat_target, lon_target, alt_target);

    // % 计算地理距离
    auto geo_distance =
        Tools::haversine_distance(lat_missile, lon_missile, lat_target,
                                  lon_target); // Haversine distance

    /**
     % 计算斜距
            slant_range(step) = norm([lat_missile - lat_target, lon_missile -
                                     lon_target, alt_missile - alt_target]);

     *
     */
    auto slant_range = arma::norm(arma::vec3{lat_missile - lat_target,
                                             lon_missile - lon_target,
                                             alt_missile - alt_target});

    /**
     *% 空速和地速
        airspeed(step) = norm(missile_velocity);
        ground_speed(step) = airspeed(step); % 如果有风速的话需要进一步计算

        % 总加速度
        total_acceleration(step) = norm(acceleration);
     *
     */
    auto airspeed = arma::norm(missile_velocity);
    auto ground_speed = airspeed; // 考虑风速影响

    // % 总加速度
    auto total_acceleration = arma::norm(m_missile_state.acceleration);


    // std::cout << "Dist: " << distance_to_target << " ";

    /**
     % 计算导弹的姿态角度
        if norm(missile_velocity) > 0
            % 计算偏航角 (yaw)
            yaw_angle(step) = atan2(missile_velocity(2), missile_velocity(1));

            % 计算俯仰角 (pitch)
            velocity_horizontal = sqrt(missile_velocity(1)^2 +
                     missile_velocity(2)^2);
            pitch_angle(step)  = atan2(missile_velocity(3),
                     velocity_horizontal);

            % 计算横滚角 (roll) - 简化处理为0，因为速度和目标不直接影响横滚角
            roll_angle(step)  = 0; % 保持不变

        end
     *
     */
    if (arma::norm(missile_velocity) > 0)
    {
        // 计算偏航角 (yaw)
        m_missile_state.yaw_angle =
            atan2(missile_velocity(0), missile_velocity(1));

        // 计算俯仰角 (pitch)
        auto velocity_horizontal =
            sqrt(missile_velocity(0) * missile_velocity(0) +
                 missile_velocity(1) * missile_velocity(1));
        m_missile_state.pitch_angle =
            atan2(missile_velocity(2), velocity_horizontal);

        // 计算横滚角 (roll) - 简化处理为0，因为速度和目标不直接影响横滚角
        m_missile_state.roll_angle = 0; // 保持不变
    }

    // % 计算导引指令加速度
    arma::vec3 target_position = m_target_state.position;
    arma::vec3 target_velocity = m_target_state.velocity;



    // auto N = 10;
    auto N = calculate_adaptive_N(distance_to_target, m_missile_state.t);
    // std::cout << "N: " << N;
    arma::vec3 a_command =
        Tools::proportional_navigation(missile_position, missile_velocity,
                                       target_position, target_velocity, N);

    /**
    % 计算推力、阻力、升力和重力
    thrust = get_thrust(t, missile_params);
    drag = get_drag(missile_velocity(1), missile_velocity(2),
    missile_velocity(3), missile_params); lift = get_lift(missile_velocity(1),
    missile_velocity(2), missile_velocity(3), missile_params); gravity =
    get_gravity(missile_position(3), state_matrix(step, 7)); dm =
    get_mass_loss(t, missile_params);

    % 组合力
    F_thrust = [thrust; 0; 0]; % 推力方向沿 x 轴
    F_drag = -drag * missile_velocity / norm(missile_velocity); %
    阻力与速度方向相反 F_lift = [0; lift; 0]; % 升力沿 y 方向 F_gravity = [0; 0;
    -gravity]; % 重力方向向下

    % 总力 = 推力 + 阻力 + 升力 + 重力 + 导引加速度产生的力
    total_force = F_thrust + F_drag' + F_lift + F_gravity + state_matrix(step,
    7) * a_command';

    % 加速度 = 总力 / 质量
    acceleration = total_force / state_matrix(step, 7);
     *
     */
    auto thrust = Tools::get_thrust(m_missile_state.t, m_missile_configs);
    auto drag = Tools::get_drag(missile_velocity(0), missile_velocity(1),
                                missile_velocity(2), missile_position(2),
                                m_missile_configs);

    auto lift = Tools::get_lift(missile_velocity(0), missile_velocity(1),
                                missile_velocity(2), missile_position(2),
                                m_missile_configs);

    auto gravity =
        Tools::get_gravity(missile_position(2), m_missile_state.total_mass);

    auto dm = Tools::get_mass_loss(m_missile_state.t, m_missile_configs);

    const auto velocity_norm = arma::norm(missile_velocity);
    arma::vec3 flight_direction = {1.0, 0.0, 0.0};
    if (velocity_norm > 1e-9)
    {
        flight_direction = missile_velocity / velocity_norm;
    }
    else
    {
        const arma::vec3 target_offset = target_position - missile_position;
        const auto target_offset_norm = arma::norm(target_offset);
        if (target_offset_norm > 1e-9)
        {
            flight_direction = target_offset / target_offset_norm;
        }
    }

    arma::vec3 F_thrust = thrust * flight_direction;      // 推力沿飞行方向
    arma::vec3 F_drag = -drag * flight_direction;         // 阻力与飞行方向相反
    arma::vec3 F_lift = {0.0, 0.0, lift};                 // 简化为垂直向上的升力
    arma::vec3 F_gravity = {0.0, 0.0, -gravity};          // 重力方向向下

    arma::vec3 total_force = F_thrust + F_drag + F_lift + F_gravity +
                             m_missile_state.total_mass * a_command;

    arma::vec3 acceleration = total_force / m_missile_state.total_mass;

    // % 限制加速度和速度
    /**
        acceleration_magnitude = norm(acceleration);
        if acceleration_magnitude > missile_max_acceleration
            acceleration = acceleration * (missile_max_acceleration /
       acceleration_magnitude); end
     */
    auto acceleration_magnitude = arma::norm(acceleration);
    if (acceleration_magnitude > m_missile_configs.missile_max_acceleration)
    {
        acceleration =
            acceleration * (m_missile_configs.missile_max_acceleration /
                            acceleration_magnitude);
    }

    /**
     *
        missile_speed = norm(state_matrix(step, 4:6));
        if missile_speed > missile_max_speed
            missile_velocity = state_matrix(step, 4:6) * (missile_max_speed / missile_speed);
            state_matrix(step+1, 4:6) = missile_velocity;
        else
            % 更新速度
            state_matrix(step+1, 4:6) = state_matrix(step, 4:6) + acceleration' * dt;
        end

        % 更新位置
        state_matrix(step+1, 1:3) = state_matrix(step, 1:3) + state_matrix(step+1, 4:6) * dt;

     *
     */
    m_missile_state.velocity = m_missile_state.velocity + acceleration * dt;

    auto missile_speed = arma::norm(m_missile_state.velocity);
    if (missile_speed > m_missile_configs.missile_max_speed && missile_speed > 1e-9)
    {
        m_missile_state.velocity =
            m_missile_state.velocity *
            (m_missile_configs.missile_max_speed / missile_speed);
    }
    m_missile_state.acceleration = acceleration;

    // 更新位置
    m_missile_state.preposition = m_missile_state.position;
    m_missile_state.position = m_missile_state.position + m_missile_state.velocity * dt;

    // 更新位置到经纬度
    Tools::enu2geodetic(m_missile_state.position(0),
                        m_missile_state.position(1),
                        m_missile_state.position(2),
                        m_missile_state.latitude0,
                        m_missile_state.longitude0,
                        m_missile_state.altitude0,
                        lat, lon, hgt);
    ref = 0;

    // 使用速度计算航向角
    roll = m_missile_state.roll_angle / arma::datum::pi * 180;
    pitch = m_missile_state.pitch_angle / arma::datum::pi * 180;
    yaw = m_missile_state.yaw_angle / arma::datum::pi * 180;
    azimuth = yaw;

    // % 更新导弹状态
    /**
        % 保证飞行高度高于100米
        if state_matrix(step+1, 3) < 100
            state_matrix(step+1, 3) = 100;
        end

        % 更新质量
        state_matrix(step+1, 7) = state_matrix(step, 7) - dm * dt;

        % 保存速度和加速度
        velocity_list(step+1) = norm(state_matrix(step+1, 4:6));
        acceleration_list(step+1) = acceleration_magnitude;
     *
     */
    // if (m_missile_state.position(2) < 10)
    // {
    //     m_missile_state.position(2) = 10;
    // }

    const double dry_mass = std::max(1.0,
                                     m_missile_configs.missile_params_total_mass -
                                         m_missile_configs.missile_params_fuel_mass);
    m_missile_state.total_mass = std::max(dry_mass, m_missile_state.total_mass - dm * dt);

    if (distance_to_target < m_missile_configs.collision_threshold)
    {
        m_missile_state.mode = WorkingMode::Impact;

        // 设定速度为0
        m_missile_state.velocity(0) = 0;
        m_missile_state.velocity(1) = 0;
        m_missile_state.velocity(2) = 0;

        // 设定加速度为0
        m_missile_state.acceleration(0) = 0;
        m_missile_state.acceleration(1) = 0;
        m_missile_state.acceleration(2) = 0;

    }
}

double msslprnv::MissileProNav::get_speed()
{
    return arma::norm(this->m_missile_state.velocity, 2);
}

int msslprnv::MissileProNav::shift_mode(int mode,
                                         const std::vector<double> &params,
                                         bool performImmediately)
{
    std::lock_guard<std::mutex> lock(shift_mode_mutex_);

    auto error = 0;

    switch (mode)
    {
    case WorkingMode::Launch:
    {
        if (params.size() != 3) {
            return 4;
        }

        if (get_mode() != WorkingMode::AttachedIdle) {
            // Only launch if missile is attached and idle
            return 1;
        }

        if (!this->is_missile_initialized()) {
            // if the missile is not initialized, throw out error
            return 2;
        }

        // A launch command already carries the initial target position.  Use it
        // to magazine the target before launch so the first command does not
        // depend on a sensing update having arrived earlier.
        auto lon0 = params.at(0);
        auto lat0 = params.at(1);
        auto alt0 = params.at(2);

        this->set_target_initial_state(lon0,
                                       lat0,
                                       alt0,
                                       this->m_missile_state.longitude0,
                                       this->m_missile_state.latitude0,
                                       this->m_missile_state.altitude0);

        this->set_target_initially_magazined();

        const arma::vec3 launch_offset =
            this->m_target_state.position - this->m_missile_state.position;
        const auto launch_offset_norm = arma::norm(launch_offset);
        if (launch_offset_norm > 1e-9)
        {
            this->m_missile_state.velocity = 100.0 * launch_offset / launch_offset_norm;
        }
        else
        {
            this->m_missile_state.velocity = {0.0, 0.0, 100.0};
        }

        this->m_missile_state.mode = mode;

        break;
    }
    case WorkingMode::SelfDestroy:
    {
        this->m_missile_state.mode = mode;
        break;
    }
    case WorkingMode::ChangeTargetLocation:
    {
        if (params.size() != 3) {
            return 1;
        }

        auto lon0 = params.at(0);
        auto lat0 = params.at(1);
        auto alt0 = params.at(2);

        this->set_target_initial_state(lon0,
                                       lat0,
                                       alt0,
                                       this->m_missile_state.longitude0,
                                       this->m_missile_state.latitude0,
                                       this->m_missile_state.altitude0);

        this->set_target_initially_magazined();

        break;
    }
    case WorkingMode::MagazineTarget:
    {
        if (params.size() != 3) {
            return 1;
        }

        auto lon0 = params.at(0);
        auto lat0 = params.at(1);
        auto alt0 = params.at(2);

        this->set_target_initial_state(lon0,
                                       lat0,
                                       alt0,
                                       this->m_missile_state.longitude0,
                                       this->m_missile_state.latitude0,
                                       this->m_missile_state.altitude0);

        this->set_target_initially_magazined();

        break;
    }
    case WorkingMode::Impact:
    case WorkingMode::AttachedIdle:
    default:
    {
        //
        break;
    }
    }

    return error;
}

int msslprnv::MissileProNav::get_mode() const
{
    return this->m_missile_state.mode;
}

double msslprnv::MissileProNav::distance_point_to_linesegment(const arma::vec3 &pre_position, const arma::vec3 &position, const arma::vec3 &point)
{
    // 计算向量AB和AC
    arma::vec AB = position - pre_position;
    arma::vec AC = point - pre_position;

    // 检查线段是否退化（A和B重合）
    double AB_sq = arma::dot(AB, AB);
    if (AB_sq < 1e-15) { // 使用小阈值处理浮点精度
        return arma::norm(AC, 2); // 返回点C到A的距离
    }

    // 计算投影参数t = (AC · AB) / ||AB||²
    double t = arma::dot(AC, AB) / AB_sq;

    // 钳位t到[0, 1]范围
    t = std::max(0.0, std::min(1.0, t));

    // 计算最近点P = A + t * AB
    arma::vec P = pre_position + t * AB;

    // 返回距离 ||C - P||
    return arma::norm(point - P, 2);
}

double msslprnv::MissileProNav::calculate_adaptive_N(double range, double time)
{
    const double min_N = 3.0;
    const double max_N = 30.0;
    const double max_range = 80000.0;

    // 距离自适应
    double range_factor = std::min(1.0, range / max_range);
    double N_range = min_N + (max_N - min_N) * (1 - range_factor);

    // 时间自适应（末段增强）
    double time_factor = std::min(1.0, time / 60.0);
    double N_time = min_N + (max_N - min_N) * time_factor;

    return (N_range + N_time) / 2.0;
}

void msslprnv::MissileProNav::reset_missile_initialized()
{
    this->missile_initialized_ = false;
}

void msslprnv::MissileProNav::reset_target_initially_magazined()
{
    this->target_initially_magazined_ = false;
}

void msslprnv::MissileProNav::set_missile_initialized()
{
    this->missile_initialized_ = true;
}

void msslprnv::MissileProNav::set_target_initially_magazined()
{
    this->target_initially_magazined_ = true;
}

bool msslprnv::MissileProNav::is_missile_initialized()
{
    return this->missile_initialized_;
}

bool msslprnv::MissileProNav::is_target_initially_magazined()
{
    return this->target_initially_magazined_;
}

msslprnv::MissileProNav::MissileProNavConfigs::MissileProNavConfigs() {}

msslprnv::MissileProNav::MissileProNavConfigs::~MissileProNavConfigs() {}

msslprnv::MissileProNav::TargetConfigs::TargetConfigs() {}

msslprnv::MissileProNav::TargetConfigs::~TargetConfigs() {}

void msslprnv::MissileProNav::Tools::geodetic2enu(double lat, double lon,
                                                  double alt, double refLat,
                                                  double refLon, double refAlt,
                                                  double &e, double &n,
                                                  double &u)
{
    /**
        a = 6378137.0; f = 1 / 298.257223563; e2 = f * (2 - f);
        lat = deg2rad(lat); lon = deg2rad(lon); refLat = deg2rad(refLat); refLon
     = deg2rad(refLon); N = a / sqrt(1 - e2 * sin(lat)^2); x = (N + alt) *
     cos(lat) * cos(lon); y = (N + alt) * cos(lat) * sin(lon); z = (N * (1 - e2)
     + alt) * sin(lat); refN = a / sqrt(1 - e2 * sin(refLat)^2); refX = (refN +
     refAlt) * cos(refLat) * cos(refLon); refY = (refN + refAlt) * cos(refLat) *
     sin(refLon); refZ = (refN * (1 - e2) + refAlt) * sin(refLat); dX = x -
     refX; dY = y - refY; dZ = z - refZ; e = -sin(refLon) * dX + cos(refLon) *
     dY; n = -sin(refLat) * cos(refLon) * dX - sin(refLat) * sin(refLon) * dY +
        cos(refLat) * dZ; u = cos(refLat) * cos(refLon) * dX + cos(refLat) *
     sin(refLon)
        * dY + sin(refLat) * dZ;
     *
     */

    double a = 6378137.0;
    double f = 1 / 298.257223563;
    double e2 = f * (2 - f);
    lat = deg2rad(lat);
    lon = deg2rad(lon);
    refLat = deg2rad(refLat);
    refLon = deg2rad(refLon);
    double N = a / sqrt(1 - e2 * sin(lat) * sin(lat));
    double x = (N + alt) * cos(lat) * cos(lon);
    double y = (N + alt) * cos(lat) * sin(lon);
    double z = (N * (1 - e2) + alt) * sin(lat);
    double refN = a / sqrt(1 - e2 * sin(refLat) * sin(refLat));
    double refX = (refN + refAlt) * cos(refLat) * cos(refLon);
    double refY = (refN + refAlt) * cos(refLat) * sin(refLon);
    double refZ = (refN * (1 - e2) + refAlt) * sin(refLat);
    double dX = x - refX;
    double dY = y - refY;
    double dZ = z - refZ;
    e = -sin(refLon) * dX + cos(refLon) * dY;
    n = -sin(refLat) * cos(refLon) * dX - sin(refLat) * sin(refLon) * dY +
        cos(refLat) * dZ;
    u = cos(refLat) * cos(refLon) * dX + cos(refLat) * sin(refLon) * dY +
        sin(refLat) * dZ;
}

void msslprnv::MissileProNav::Tools::enu2geodetic(
    double e, double n, double u, double refLat, double refLon, double refAlt,
    double &lat_deg, double &lon_deg, double &alt_m)
{
    /**
     * % ENU坐标转换为地理坐标 (经纬度和海拔高度)
     *   % 输入: e, n, u - 东北天坐标 (米)
     *   %       refLat, refLon, refAlt - 参考点的纬度、经度和海拔高度
     *   % 输出: lat_deg, lon_deg, alt_m - 地理坐标 (度，度，米)
     *
     *   % 参考椭球参数
     *   a = 6378137.0;  % 长半轴
     *   f = 1 / 298.257223563;  % 扁率
     *   e2 = f * (2 - f);  % 第一偏心率平方
     *
     *   % 经纬度转换为弧度
     *   refLat = deg2rad(refLat);
     *   refLon = deg2rad(refLon);
     *
     *   % 计算N值
     *   N = a / sqrt(1 - e2 * sin(refLat)^2);
     *
     *   % 参考点的ECEF坐标系
     *   refX = (N + refAlt) * cos(refLat) * cos(refLon);
     *   refY = (N + refAlt) * cos(refLat) * sin(refLon);
     *   refZ = (N * (1 - e2) + refAlt) * sin(refLat);
     *
     *   % 计算地球中心直角坐标 (ECEF)
     *   x = refX + (-sin(refLon) * e - sin(refLat) * cos(refLon) * n +
     * cos(refLat) * cos(refLon) * u); y = refY + (cos(refLon) * e - sin(refLat)
     * * sin(refLon) * n + cos(refLat) * sin(refLon) * u); z = refZ +
     * (cos(refLat) * n + sin(refLat) * u);
     *
     *   % 转换回经纬度
     *   lon_rad = atan2(y, x);
     *   p = sqrt(x^2 + y^2);
     *   lat_rad = atan2(z, p * (1 - e2));
     *
     *   % 使用迭代法求解纬度
     *   lat_rad_old = 0;
     *   while abs(lat_rad - lat_rad_old) > 1e-12
     *       lat_rad_old = lat_rad;
     *       N = a / sqrt(1 - e2 * sin(lat_rad)^2);
     *       lat_rad = atan2(z + e2 * N * sin(lat_rad), p);
     *   end
     *
     *   % 转换为度数
     *   lat_deg = rad2deg(lat_rad);
     *   lon_deg = rad2deg(lon_rad);
     *
     *   % 计算海拔高度
     *   N = a / sqrt(1 - e2 * sin(lat_rad)^2);
     *   alt_m = p / cos(lat_rad) - N;
     *
     */
    double a = 6378137.0;
    double f = 1 / 298.257223563;
    double e2 = f * (2 - f);
    refLat = deg2rad(refLat);
    refLon = deg2rad(refLon);
    double N = a / sqrt(1 - e2 * sin(refLat) * sin(refLat));

    double refX = (N + refAlt) * cos(refLat) * cos(refLon);
    double refY = (N + refAlt) * cos(refLat) * sin(refLon);
    double refZ = (N * (1 - e2) + refAlt) * sin(refLat);

    double x = refX + (-sin(refLon) * e - sin(refLat) * cos(refLon) * n +
                       cos(refLat) * cos(refLon) * u);
    double y = refY + (cos(refLon) * e - sin(refLat) * sin(refLon) * n +
                       cos(refLat) * sin(refLon) * u);
    double z = refZ + (cos(refLat) * n + sin(refLat) * u);

    double lon_rad = atan2(y, x);
    double p = sqrt(x * x + y * y);
    double lat_rad = atan2(z, p * (1 - e2));

    double lat_rad_old = 0;
    while (abs(lat_rad - lat_rad_old) > 1e-12)
    {
        lat_rad_old = lat_rad;
        N = a / sqrt(1 - e2 * sin(lat_rad) * sin(lat_rad));
        lat_rad = atan2(z + e2 * N * sin(lat_rad), p);
    }

    lat_deg = rad2deg(lat_rad);
    lon_deg = rad2deg(lon_rad);

    N = a / sqrt(1 - e2 * sin(lat_rad) * sin(lat_rad));
    alt_m = p / cos(lat_rad) - N;
}

double msslprnv::MissileProNav::Tools::haversine_distance(double lat1,
                                                          double lon1,
                                                          double lat2,
                                                          double lon2)
{
    /**
     % Haversine distance function
        function d = haversine_distance(lat1, lon1, lat2, lon2)
            R = 6371000; % 地球半径 (米)
            lat1 = deg2rad(lat1);
            lon1 = deg2rad(lon1);
            lat2 = deg2rad(lat2);
            lon2 = deg2rad(lon2);

            dlat = lat2 - lat1;
            dlon = lon2 - lon1;

            a = sin(dlat/2)^2 + cos(lat1) * cos(lat2) * sin(dlon/2)^2;
            c = 2 * atan2(sqrt(a), sqrt(1 - a));

            d = R * c;
        end
     *
     */
    double R = 6371000;
    lat1 = deg2rad(lat1);
    lon1 = deg2rad(lon1);
    lat2 = deg2rad(lat2);
    lon2 = deg2rad(lon2);

    double dlat = lat2 - lat1;
    double dlon = lon2 - lon1;

    double a = sin(dlat / 2) * sin(dlat / 2) +
               cos(lat1) * cos(lat2) * sin(dlon / 2) * sin(dlon / 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    return R * c;
}

arma::vec3 msslprnv::MissileProNav::Tools::proportional_navigation(arma::vec3 missile_position,
                                                                   arma::vec3 missile_velocity,
                                                                   arma::vec3 target_position,
                                                                   arma::vec3 target_velocity,
                                                                   double N)
{
    /**
     * % 计算导引指令加速度
        % N 是比例导引常数（一般取 3~5）

        % 计算导弹与目标之间的相对位置和速度
        relative_position = target_position - missile_position; % 相对位置向量
        relative_velocity = target_velocity - missile_velocity; % 相对速度向量

        % 计算视线角速率 (line-of-sight rate)
        r = norm(relative_position); % 导弹与目标之间的距离
        lambda_dot = cross(relative_position, relative_velocity) / r^2; %
     视线角速率

        % 指令加速度（导引律），调整导弹加速度
        a_command = N * cross(lambda_dot, missile_velocity);
     *
     */

    DebugVector dbgvct;

    dbgvct.load(missile_position);
    dbgvct.load(missile_velocity);
    dbgvct.load(target_position);
    dbgvct.load(target_velocity);

    arma::vec3 relative_position = target_position - missile_position;
    arma::vec3 relative_velocity = target_velocity - missile_velocity;

    auto r = arma::norm(relative_position);
    arma::vec3 lambda_dot =
        arma::cross(relative_position, relative_velocity) / (r * r + 1e-12);

    return N * arma::cross(lambda_dot, missile_velocity);
}

double msslprnv::MissileProNav::Tools::get_drag(
    double vx, double vy, double vz, double altitude,
    const MissileProNavConfigs &missile_configs)
{
    /**
     function drag = get_drag(vx, vy, vz, missile_params)
        % 计算空气阻力
        V = norm([vx, vy, vz]); % 速度大小
        rho = get_air_density(altitude); % 计算空气密度，假设 z 为高度
        Cd = missile_params.drag_coefficient; % 阻力系数
        A = missile_params.cross_section_area; % 导弹的迎风面积
        drag = 0.5 * rho * V^2 * Cd * A; % 阻力公式
    end

     *
     */
    auto V = arma::norm(arma::vec3{vx, vy, vz});
    auto rho = get_air_density(altitude);
    auto Cd = missile_configs.missile_params_drag_coefficient;
    auto A = missile_configs.missile_params_cross_section_area;

    return 0.5 * rho * V * V * Cd * A;
}

double msslprnv::MissileProNav::Tools::get_air_density(double altitude)
{
    /**
     function rho = get_air_density(altitude)
        % 简化的标准大气模型，根据高度计算空气密度
        if altitude < 11000 % 11 km 以下
            T = 288.15 - 0.00649 * altitude; % 温度随高度变化
            P = 101325 * (1 - 0.00649 * altitude / 288.15)^5.2561; %
    压力随高度变化 else % 11 km 以上 T = 216.65; % 温度为常数 P = 22632 *
    exp(-0.000157 * (altitude - 11000)); % 压力随高度指数衰减 end R = 287.05; %
    气体常数 rho = P / (R * T); % 计算空气密度 end
     *
     */
    if (altitude < 11000)
    {
        auto T = 288.15 - 0.00649 * altitude;
        auto P = 101325 * pow(1 - 0.00649 * altitude / 288.15, 5.2561);
        auto R = 287.05;
        return P / (R * T);
    }
    else
    {
        auto T = 216.65;
        auto P = 22632 * exp(-0.000157 * (altitude - 11000));
        auto R = 287.05;
        return P / (R * T);
    }
}

double msslprnv::MissileProNav::Tools::get_lift(
    double vx, double vy, double vz, double altitude,
    const MissileProNavConfigs &missile_configs)
{
    /**
     function lift = get_lift(vx, vy, vz, missile_params)
            % 简化升力计算 (假设升力随速度平方变化)
            V = norm([vx, vy, vz]); % 速度大小
            rho = get_air_density(altitude); % 计算空气密度
            Cl = missile_params.lift_coefficient; % 升力系数
            A = missile_params.wing_area; % 导弹的翼面积
            lift = 0.5 * rho * V^2 * Cl * A; % 升力公式
        end
     *
     */
    auto V = arma::norm(arma::vec3{vx, vy, vz});
    auto rho = get_air_density(altitude);
    auto Cl = missile_configs.missile_params_lift_coefficient;
    auto A = missile_configs.missile_params_wing_area;

    return 0.5 * rho * V * V * Cl * A;
}

double msslprnv::MissileProNav::Tools::get_gravity(double u,
                                                   double mass)
{
    /**
     function gravity = get_gravity(z, mass)
        % 重力随高度变化
        g0 = 9.81; % 地面上的重力加速度
        Re = 6371000; % 地球半径（米）
        gravity = mass * g0 * (Re / (Re + z))^2; % 高度 z 上的重力
    end
     *
     */
    double g0 = 9.81;
    double Re = 6371000;
    return mass * g0 * (Re / (Re + u)) * (Re / (Re + u));
}

double msslprnv::MissileProNav::Tools::get_mass_loss(
    double t, const MissileProNavConfigs &missile_configs)
{
    /**
     function dm = get_mass_loss(t, missile_params)
        % 燃料消耗模型 (假设燃料燃烧速率恒定)
        if t <= missile_params.burn_time
            dm = missile_params.fuel_mass / missile_params.burn_time; %
    每秒消耗质量 else dm = 0; % 燃烧结束后不再消耗燃料 end end
     *
     */
    if (t <= missile_configs.missile_params_burn_time)
    {
        if (missile_configs.missile_params_burn_time <= 1e-9 ||
            missile_configs.missile_params_fuel_mass <= 0.0)
        {
            return 0;
        }
        return missile_configs.missile_params_fuel_mass /
               missile_configs.missile_params_burn_time;
    }
    else
    {
        return 0;
    }
}

double msslprnv::MissileProNav::Tools::get_thrust(
    double t, const MissileProNavConfigs &missile_configs)
{
    /**
     function thrust = get_thrust(t, missile_params)
        % 确保 max_thrust 和 burn_time 存在于导弹参数中
        if isfield(missile_params, 'max_thrust') && isfield(missile_params,
    'burn_time') if t <= missile_params.burn_time thrust =
    missile_params.max_thrust * (1 - t / missile_params.burn_time);  %
    燃烧阶段的推力线性递减 else thrust = 0;  % 燃烧时间结束后无推力 end else
            error('导弹参数中缺少 max_thrust 或 burn_time 字段。');
        end
    end
     *
     */
    if (t <= missile_configs.missile_params_burn_time)
    {
        return missile_configs.missile_params_max_thrust *
               (1 - t / missile_configs.missile_params_burn_time);
    }
    else
    {
        return 0;
    }
}

msslprnv::MissileProNav::MissileProNavStates::MissileProNavStates() {}

msslprnv::MissileProNav::MissileProNavStates::~MissileProNavStates() {}

msslprnv::MissileProNav::TargetState::TargetState() {}

msslprnv::MissileProNav::TargetState::~TargetState() {}
