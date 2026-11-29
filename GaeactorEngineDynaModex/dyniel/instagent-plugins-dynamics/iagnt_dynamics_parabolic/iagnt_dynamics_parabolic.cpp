#include "iagnt_dynamics_parabolic.h"
#include "InstagentUtilities.h"
#include "Instagent.h"
#include "InstagentWaypoint.h"

iagnt_dynamics_parabolic::iagnt_dynamics_parabolic(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_parabolic::~iagnt_dynamics_parabolic()
{
}

iagnt::DynamicsBase *iagnt_dynamics_parabolic::create_plugin(QObject *parent)
{
    iagnt_dynamics_parabolic* t(new iagnt_dynamics_parabolic(parent));
    return t;
}

void iagnt_dynamics_parabolic::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_parabolic::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_parabolic::build_runtime_last_tangent_waypoints()
{
    return QJsonObject();
}

void iagnt_dynamics_parabolic::update_runtime_major_waypoints(const QJsonObject &jo)
{
    // 使用上一动力学的末端航路点，提取朝向方向，并根据当前动力学设定的速度值，构造抛物线的初始条件
    iagnt::InstagentKeys k;
    QJsonArray wpsja = jo[k.key_waypoints].toArray();
    assert(wpsja.size() >= 2);
    if (wpsja.size() < 2) {
        return;
    }
    iagnt::SplineTaskPackage tp(nullptr);
    tp.load_waypoints(wpsja);
    iagnt::InstagentWaypointEx twp;

    tp.fetch_waypoint(0, twp);
    this->lon_prev_ = twp.lon_;
    this->lat_prev_ = twp.lat_;
    this->hgt_prev_ = twp.hgt_;
    this->ref_prev_ = twp.ref_;

    tp.fetch_waypoint(1, twp);
    this->lon_ = twp.lon_;
    this->lat_ = twp.lat_;
    this->hgt_ = twp.hgt_;
    this->ref_ = twp.ref_;

    auto dist = iagnt::InstagentUtilities::lonlat_distance(this->lon_,
                                                    this->lat_,
                                                    this->lon_prev_,
                                                    this->lat_prev_);

    assert(fabs(dist) >= 1E-20 || fabs(this->hgt_ - this->hgt_prev_) >= 1E-20);

    /// 速度初始化
    this->speedrt_ = agent()->speed();
}

void iagnt_dynamics_parabolic::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_parabolic::step(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }
    auto x_prv = 0.0;
    auto y_prv = 0.0;

    auto x_cur = 0.0;
    auto y_cur = 0.0;

    iagnt::InstagentUtilities::lonlat2xy(this->lon_,
                                         this->lat_,
                                         this->lon_prev_,
                                         this->lat_prev_,
                                         x_cur,
                                         y_cur);

    // 上一点和当前点，在以上一点经纬度为原点的笛卡尔坐标系下的坐标
    arma::vec3 lprv = {x_prv, y_prv, this->hgt_prev_};
    arma::vec3 lcur = {x_cur, y_cur, this->hgt_};

    // 速度方向
    arma::vec3 vdir = lcur - lprv;
    arma::vec3 vprv = vdir;
    double sdir = arma::norm(vdir, 2);
    if (sdir > 1E-20) {
        // 还原上一时刻的速度值
        vprv = vdir / sdir * speedrt_;
    }

    // 加速度竖直向下，大小为g_
    arma::vec3 a = {0.0, 0.0, -9.81};

    // 刷新当前速度值
    arma::vec3 vcur = vprv + a * dt;

    // 刷新速度量大小
    speedrt_ = arma::norm(vcur, 2);
    this->agent()->set_speed(speedrt_);

    arma::vec3 da = 0.5 * dt * dt * a;
    arma::vec3 dv = dt * vcur;

    // 更新的位移向量
    arma::vec3 dc = dv + da;

    // 更新位置
    arma::vec3 lnxt = lcur + dc;

    // 将位置转换会笛卡尔坐标
    double nxt_lon0 = 0.0;
    double nxt_lat0 = 0.0;
    iagnt::InstagentUtilities::xy2lonlat(lnxt(0),
                                         lnxt(1),
                                         this->lon_prev_,
                                         this->lat_prev_,
                                         nxt_lon0,
                                         nxt_lat0);

    auto nxt_hgt0 = lnxt(2);


    // 更新数据
    this->lon_prev_ = this->lon_;
    this->lat_prev_ = this->lat_;
    this->hgt_prev_ = this->hgt_;
    this->ref_prev_ = this->ref_;

    this->lon_ = nxt_lon0;
    this->lat_ = nxt_lat0;
    this->hgt_ = nxt_hgt0;

}

void iagnt_dynamics_parabolic::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_;
    lat = this->lat_;
    hgt = this->hgt_;
    ref = this->ref_;
}

void iagnt_dynamics_parabolic::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = 0.0;
    pitch = iagnt::InstagentUtilities::lonlat_pitch(this->lon_prev_,
                                                    this->lat_prev_,
                                                    this->hgt_prev_,
                                                    this->lon_,
                                                    this->lat_,
                                                    this->hgt_);
    azimuth = iagnt::InstagentUtilities::lonlat_azimuth(this->lon_prev_, this->lat_prev_,
                                                        this->lon_, this->lat_);
}
void iagnt_dynamics_parabolic::prev_position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = this->ref_prev_;
}

void iagnt_dynamics_parabolic::prev_attitude(double& roll, double& pitch, double& azimuth)
{
    return attitude(roll, pitch, azimuth);
}

void iagnt_dynamics_parabolic::quit()
{


    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}
