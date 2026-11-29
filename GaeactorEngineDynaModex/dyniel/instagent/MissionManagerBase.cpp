#include "MissionManagerBase.h"
#include "TaskPackageBase.h"
#include "DynamicsBase.h"
#include "InstagentGlobals.h"
#include "Instagent.h"

#include "easy/profiler.h"
namespace iagnt {

MissionManagerBase::MissionManagerBase(DynamicsBase* dynamics, QObject *parent)
    : QObject(nullptr)
    , dynamics_(dynamics)
{

}

void MissionManagerBase::prepare(QStringList &errors)
{
    Q_UNUSED(errors)

//    EASY_FUNCTION(profiler::colors::Green)

    // 初始化航路基础样条曲线
    bool ok = false;
    auto c = this->major_course(ok);
    if (!ok) {
        return;
    }
    if (c->waypoint_size() <= 0) {
        // quit preparations
        return;
    }
    c->prepare();
}

void MissionManagerBase::reset()
{
    //    if (this->is_immobile_agent()) {
    //        return;
    //    }
    this->shift_to_course(this->major_course_index_);
    //    this->current_course_index_ = this->major_course_index_;
}


void MissionManagerBase::step(const double &dt,
                                double &lon,
                                double &lat,
                                double &hgt,
                                int &ref,
                                double &roll,
                                double &pitch,
                                double &azimuth)
{
    _step(dynamics_->agent()->speed(),
          dt,
          lon,
          lat,
          hgt,
          ref,
          roll,
          pitch,
          azimuth);
}

void MissionManagerBase::prestep(const double &abss,
                                 double &lon,
                                 double &lat,
                                 double &hgt,
                                 int &ref)
{
    _prestep(abss, lon, lat, hgt, ref);
}


void MissionManagerBase::_step(const double& v,
                                 const double &dt,
                                 double &lon,
                                 double &lat,
                                 double &hgt,
                                 int &ref,
                                 double& roll,
                                 double& pitch,
                                 double& azimuth)
{

    // to trigger transitioning, call `init_transit`
    if (this->transition_manager_->is_transitioning()) {
        this->transition_manager_->step(v, dt, lon, lat, hgt, ref, roll, pitch, azimuth);
        if (this->transition_manager_->overshoot()) {
            this->transition_manager_->set_is_transitioning(false);
            this->shift_to_course(this->transition_manager_->crs_index_to());
        }
    } else {
        bool ok = false;
        auto crs = this->current_course(ok);
        if (ok) {
            crs->step(v, dt, lon, lat, hgt, ref, roll, pitch, azimuth);
        }
        //        this->current_course(ok).step(v, dt, lon, lat, hgt, ref, roll, pitch, azimuth);
    }

}



void MissionManagerBase::_step_prev(double &lon,
                               double &lat,
                               double &hgt,
                               int &ref,
                               double& roll,
                               double& pitch,
                               double& azimuth)
{

    // to trigger transitioning, call `init_transit`
    if (this->transition_manager_->is_transitioning()) {
        this->transition_manager_->step_prev(lon, lat, hgt, ref, roll, pitch, azimuth);

    } else {
        bool ok = false;
        auto crs = this->current_course(ok);
        if (ok) {
            crs->step_prev(lon, lat, hgt, ref, roll, pitch, azimuth);
        }
        //        this->current_course(ok).step(v, dt, lon, lat, hgt, ref, roll, pitch, azimuth);
    }

}


void MissionManagerBase::_prestep(const double &abss,
                                  double &lon,
                                  double &lat,
                                  double &hgt,
                                  int &ref)
{
    bool ok = false;
    auto crs = this->current_course(ok);
    if (ok) {
        crs->prestep(abss, lon, lat, hgt, ref);
    }
}

int MissionManagerBase::current_course_index() const
{
    return current_course_index_;
}

double MissionManagerBase::current_total_distance(bool &ok)
{
    auto crs = this->current_course(ok);
    if (ok) {
        return crs->current_totals();
    } else {
        return 0.0;
    }
}

bool MissionManagerBase::is_overshot()
{
    bool ok = false;
    auto crs = this->current_course(ok);
    if (!ok) {
        return true;
    } else {
        return crs->overshoot();
    }
}

bool MissionManagerBase::is_valid()
{
    bool ok = false;
    auto crs = this->current_course(ok);
    if (!ok) {
        return false;
    } else {
        return crs->isValid();
    }
}

void MissionManagerBase::position(double &lon, double &lat, double &hgt, int &ref)
{
    double roll, pitch, azimuth;
    return _step(0, iagnt::small_dt, lon, lat, hgt, ref, roll, pitch, azimuth);
}

void MissionManagerBase::attitude(double &roll, double &pitch, double &azimuth)
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    return _step(0, 0.005, lon, lat, hgt, ref, roll, pitch, azimuth);
}


void MissionManagerBase::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    double roll, pitch, azimuth;
    return _step_prev(lon, lat, hgt, ref, roll, pitch, azimuth);
}

void MissionManagerBase::prev_attitude(double &roll, double &pitch, double &azimuth)
{
    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    return _step_prev(lon, lat, hgt, ref, roll, pitch, azimuth);
}


QJsonObject MissionManagerBase::last_tangent_wps()
{
    bool ok = false;
    auto c =this->current_course(ok);
    QJsonArray wpsja;

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;

    c->prevprev_position(lon, lat, hgt, ref);
    twp.from_arma({lon, lat, hgt, static_cast<double>(ref) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    c->prev_position(lon, lat, hgt, ref);
    twp.from_arma({lon, lat, hgt, static_cast<double>(ref) , 100});
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

QJsonObject MissionManagerBase::last_wps(const double tgtlon,
                                           const double tgtlat,
                                           const double tgthgt,
                                           const int tgtref)
{
    bool ok = false;
    auto c =this->current_course(ok);
    QJsonArray wpsja;
    QJsonArray wpsprevprevja;
    QJsonArray wpsprevja;

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段

    c->prev_position(lon, lat, hgt, ref);
    wpsprevprevja << lon << lat << hgt << ref << 0;
    wpsja.append(wpsprevprevja);

    //c.prev_position(tgtlon, tgtlat, tgthgt, tgtref);
    wpsprevja     << tgtlon << tgtlat << tgthgt << tgtref << 100;
    wpsja.append(wpsprevja);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

TaskPackageBase *MissionManagerBase::major_course(bool& ok)
{
    return get_course(this->major_course_index_, ok);
}

TaskPackageBase *MissionManagerBase::current_course(bool& ok)
{
    return get_course(this->current_course_index_, ok);
}

TaskPackageBase *MissionManagerBase::get_course(const int &index, bool& ok)
{
    if (this->has_course(index)) {
        ok = true;
        return this->courses_[index];
    } else {
        ok = false;
        return nullptr;
    }
}


void MissionManagerBase::prepare_course(const int &index)
{
    this->courses_[index]->prepare();
}

void MissionManagerBase::shift_to_course(const int &index)
{
    this->current_course_index_ = index;
}

bool MissionManagerBase::has_course(const int &index)
{
    return this->courses_.contains(index);
}

QList<int> MissionManagerBase::get_course_indices() const
{
    return this->courses_.keys();
}

void MissionManagerBase::init_transit(const int to_index)
{
    this->transition_manager_->init_transition_settings(this, to_index);
}

int MissionManagerBase::major_course_index() const
{
    return major_course_index_;
}

double iagnt::MissionManagerBase::summary_total_distance(bool &ok)
{
    auto crs = this->current_course(ok);
    if (ok) {
        return crs->summary_totals();
    } else {
        return 0.0;
    }
}

void MissionManagerBase::reset_total_distance_if_using_closed_loop()
{
    // by default, DO NOTHING to close the loop
    return;
}






}
