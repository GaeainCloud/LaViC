#include "iagnt_dynamics_wasd_on_ground.h"
#include "InstagentGlobals.h"
#include "InstagentStopCondition.h"
#include "InstagentWaypointPack.h"
#include "InstagentUtilities.h"

iagnt_dynamics_wasd_on_ground::iagnt_dynamics_wasd_on_ground(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_wasd_on_ground::~iagnt_dynamics_wasd_on_ground()
{
}

iagnt::DynamicsBase *iagnt_dynamics_wasd_on_ground::create_plugin(QObject *parent)
{
    iagnt_dynamics_wasd_on_ground* t(new iagnt_dynamics_wasd_on_ground(parent));
    return t;
}

void iagnt_dynamics_wasd_on_ground::bind_agent(iagnt::Instagent *agent)
{
    // call the parent interface
    iagnt::DynamicsBase::bind_agent(agent);

    // your bind agent code goes here, OPTIONALLY
}

void iagnt_dynamics_wasd_on_ground::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

}

void iagnt_dynamics_wasd_on_ground::finalize()
{
    iagnt::DynamicsBase::finalize();
}

QJsonObject iagnt_dynamics_wasd_on_ground::build_runtime_last_tangent_waypoints()
{
    QJsonArray wpsja;
    QJsonArray wpsprevprevja;
    QJsonArray wpsprevja;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;
    twp.from_arma({longitude_cur_, latitude_cur_, 0.0, static_cast<double>(ref_constant_) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);
    twp.from_arma({longitude_nxt_, latitude_nxt_, 0.0, static_cast<double>(ref_constant_) , 100});
    twp.to_json_object(wpjo);
    wpsja.append(wpsprevja);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_wasd_on_ground::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    auto wpja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);

    auto nj = wpja.size();
    if (nj >= 2) {
        auto j = 0;
        {
            auto wpjo0 = wpja.at(j).toObject();
            iagnt::InstagentWaypointEx wp;
            wp.from_json_object(wpjo0);
            this->longitude_cur_ = wp.lon_;
            this->latitude_cur_ = wp.lat_;
        }
        j++;
        {
            auto wpjo0 = wpja.at(j).toObject();
            iagnt::InstagentWaypointEx wp;
            wp.from_json_object(wpjo0);
            this->longitude_nxt_ = wp.lon_;
            this->latitude_nxt_ = wp.lat_;
        }

        // compute the azimuth
        this->azimuth_expected_ = iagnt::InstagentUtilities::lonlat_azimuth(this->longitude_cur_,
                                                                       this->latitude_cur_,
                                                                        this->longitude_nxt_,
                                                                        this->latitude_nxt_);
    }

    this->wpkjo_ = wpkjo;
}

QJsonObject iagnt_dynamics_wasd_on_ground::build_runtime_last_targeting_waypoints(const double tgtlon,
                                                                                  const double tgtlat,
                                                                                  const double tgthgt,
                                                                                  const int tgtref)
{
    QJsonArray wpsja;
    QJsonArray wpsprevprevja;
    QJsonArray wpsprevja;

    wpsprevprevja << this->longitude_cur_
                  << this->latitude_cur_
                  << 0.0
                  << this->ref_constant_
                  << 0;
    wpsja.append(wpsprevprevja);

    wpsprevja     << tgtlon
              << tgtlat
              << tgthgt
              << tgtref
              << 100;
    wpsja.append(wpsprevja);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_wasd_on_ground::prepare(QStringList &errors)
{



    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

void iagnt_dynamics_wasd_on_ground::step(double &lon,
                                         double &lat,
                                         double &hgt,
                                         int &ref,
                                         double &roll,
                                         double &pitch,
                                         double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" "<<std::endl;
    }
    const auto speed = this->agent()->speed();
    const auto ds = speed * dt;

    this->lon_prev_ = this->longitude_nxt_;
    this->lat_prev_ = this->latitude_nxt_;

    iagnt::InstagentUtilities::translate_lon_lat(this->longitude_cur_,
                                                 this->latitude_cur_,
                                                 ds,
                                                 this->azimuth_expected_,
                                                 this->longitude_nxt_,
                                                 this->latitude_nxt_);

    lon = this->longitude_nxt_;
    lat = this->latitude_nxt_;
    hgt = this->ref_constant_;

    this->longitude_cur_ = this->longitude_nxt_;
    this->latitude_cur_ = this->latitude_nxt_;

    roll = 0.0;
    pitch = 0.0;
    azimuth = this->azimuth_expected_;

}

void iagnt_dynamics_wasd_on_ground::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->longitude_cur_;
    lat = this->latitude_cur_;
    hgt = 0.0;
    ref = this->ref_constant_;
}

void iagnt_dynamics_wasd_on_ground::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = 0.0;
    pitch = 0.0;
    azimuth = this->azimuth_expected_;
}

void iagnt_dynamics_wasd_on_ground::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = 0.0;
    ref = this->ref_constant_;
}

void iagnt_dynamics_wasd_on_ground::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    roll = 0.0;
    pitch = 0.0;
    azimuth = this->azimuth_expected_;
}

void iagnt_dynamics_wasd_on_ground::quit()
{
    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}
