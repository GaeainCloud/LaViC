#include "iagnt_dynamics_immobility.h"
#include "InstagentWaypoint.h"
#include "InstagentUtilities.h"
#include "Instagent.h"
#include "InstagentWaypointPack.h"

iagnt_dynamics_immobility::iagnt_dynamics_immobility(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_immobility::~iagnt_dynamics_immobility()
{
}

iagnt::DynamicsBase *iagnt_dynamics_immobility::create_plugin(QObject *parent)
{
    iagnt_dynamics_immobility* t(new iagnt_dynamics_immobility(parent));
    return t;
}

void iagnt_dynamics_immobility::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_immobility::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_immobility::build_runtime_last_tangent_waypoints()
{
    QJsonArray wpsja;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;
    twp.from_arma({curlon_, curlat_, curhgt_, static_cast<double>(curref_) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);
    twp.from_arma({curlon_, curlat_, curhgt_ + 10.0, static_cast<double>(curref_) , 0});
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_immobility::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    auto lon_corr = 0.0;
    auto lat_corr = 0.0;
    auto hgt_corr = 0.0;

    auto use_correction = extract_position_correction(wpja, lon_corr, lat_corr, hgt_corr);

    iagnt::InstagentKeys k;
    QJsonArray wpsja = wpkjo["wps"].toArray();
//    assert(wpsja.size() >= 1);
    if (wpsja.size() < 1) {
        return;
    }
    iagnt::SplineTaskPackage tp(this);
    tp.load_waypoints(wpsja);
    iagnt::InstagentWaypointEx twp;

    tp.fetch_waypoint(0, twp);
    if (use_correction) {
        // 使用修正量
        iagnt::DynamicsBase::apply_position_correction(twp, lon_corr, lat_corr, hgt_corr);
    }

    this->lon_prev_ = this->curlon_;
    this->lat_prev_ = this->curlat_;
    this->hgt_prev_ = this->curhgt_;
    this->ref_prev_ = this->curref_;

    this->curlon_ = twp.lon_;
    this->curlat_ = twp.lat_;
    this->curhgt_ = twp.hgt_;
    this->curref_ = twp.ref_;
}

void iagnt_dynamics_immobility::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_immobility::step(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
//    const auto dt = this->agent()->runtime_delta_t();

    // std::cout<<"------ iagnt_dynamics_immobility step ------ "<< this->curlon_<<" "<<this->curlat_<<" "<<std::endl;
    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;
    roll = 0.0;
    pitch = 0.0;
    azimuth = 0.0;
    this->agent()->set_speed(0.0);
}

void iagnt_dynamics_immobility::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;
}

void iagnt_dynamics_immobility::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = 0.0;
    pitch = 0.0;
    azimuth = this->agent()->azimuth0();


    this->roll_prev_ = 0.0;
    this->pitch_prev_ = 0.0;
    this->azimuth_prev_ = azimuth;
}

void iagnt_dynamics_immobility::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = this->ref_prev_;
}

void iagnt_dynamics_immobility::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}

void iagnt_dynamics_immobility::quit()
{

    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}
