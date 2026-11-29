#include "iagnt_dynamics_pronav.h"
#include "InstagentUtilities.h"
#include "Instagent.h"
#include "InstagentStopCondition.h"
#include "InstagentWaypointPack.h"
#include "InstagentWaypoint.h"
#include "easy/profiler.h"
#include <algorithm>
#include <cmath>

namespace {
bool is_valid_lla(double lon, double lat, double hgt)
{
    return std::isfinite(lon) && std::isfinite(lat) && std::isfinite(hgt)
        && lon >= -180.0 && lon <= 180.0
        && lat >= -90.0 && lat <= 90.0;
}

bool is_finite_vec3(const arma::vec3 &value)
{
    return std::isfinite(value(0))
        && std::isfinite(value(1))
        && std::isfinite(value(2));
}
}

iagnt_dynamics_pronav::iagnt_dynamics_pronav(QObject *parent)
    : iagnt::DynamicsBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

iagnt_dynamics_pronav::~iagnt_dynamics_pronav()
{
}

iagnt::DynamicsBase *iagnt_dynamics_pronav::create_plugin(QObject *parent)
{
    iagnt_dynamics_pronav* t(new iagnt_dynamics_pronav(parent));
    return t;
}

void iagnt_dynamics_pronav::initialize(const QJsonObject &initjo)
{
    iagnt::DynamicsBase::initialize(initjo);

    qDebug()<<" "<<this->plugin_default_settings();
    auto dynSettings = this->plugin_default_settings()["dynSettings"].toObject();
    if(dynSettings.contains("max_g"))
    {
        this->m_max_g = dynSettings["max_g"].toDouble(100);
    }

    if(dynSettings.contains("N"))
    {
        this->m_N = dynSettings["N"].toInt(5);
    }

    if (dynSettings.contains("max_internal_dt"))
    {
        this->m_max_internal_dt = dynSettings["max_internal_dt"].toDouble(this->m_max_internal_dt);
    }

    if(dynSettings.contains("vicinity_distance")){
        this->agent()->stop_cond()->set_vicinity_distance(dynSettings["vicinity_distance"].toDouble());
    }
}

void iagnt_dynamics_pronav::finalize()
{
    iagnt::DynamicsBase::finalize();
}

iagnt::NavigationReturnType iagnt_dynamics_pronav::get_new_aux_wps(const double &dt,
                                                                  const double &tgtlon,
                                                                  const double &tgtlat,
                                                                  const double &tgthgt,
                                                                  const int &tgtref,
                                                                  const double &tgtsimtimestamp,
                                                                  double &curlon,
                                                                  double &curlat,
                                                                  double &curhgt,
                                                                  int &curref,
                                                                  double &a_x,
                                                                  double &a_y,
                                                                  double &a_z)
{
    if (!std::isfinite(dt) || dt <= EPSILON_12
        || !is_valid_lla(this->curlon_, this->curlat_, this->curhgt_)
        || !is_valid_lla(this->curlon_prev_, this->curlat_prev_, this->curhgt_prev_)
        || !is_valid_lla(tgtlon, tgtlat, tgthgt)) {
        return iagnt::NavigationReturnByPursuerAlmostFreezed;
    }

    const auto hgt_to_gneg = -1.0;
    const auto N = m_N;

    curlon = this->curlon_;
    curlat = this->curlat_;
    curhgt = this->curhgt_;
    curref = this->curref_;

    auto curhgt_g = curhgt * hgt_to_gneg;

    auto curx = 0.0;
    auto cury = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(curlon,
                                        curlat,
                                        this->reflon_,
                                        this->reflat_,
                                        curx,
                                        cury);
    arma::vec3 lcur = {curx, cury, curhgt_g};

    auto curx_prev = 0.0;
    auto cury_prev = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(curlon_prev_,
                                        curlat_prev_,
                                        this->reflon_,
                                        this->reflat_,
                                        curx_prev,
                                        cury_prev);

    arma::vec3 Rcur = {curx - curx_prev,
                       cury - cury_prev,
                       curhgt_g - curhgt_prev_ * hgt_to_gneg};

    const double velocity_dt = std::isfinite(m_last_dt) && m_last_dt > EPSILON_12
        ? m_last_dt
        : dt;
    arma::vec3 Vcur1 = Rcur / velocity_dt;
    arma::vec3 Vcur = Vcur1;

    if (!is_finite_vec3(Vcur) || arma::norm(Vcur) < EPSILON_20) {
        m_last_dt = dt;
        return iagnt::NavigationReturnByPursuerAlmostFreezed;
    }

    double max_g = m_max_g * 9.8;

    auto tgtx = 0.0;
    auto tgty = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(tgtlon,
                                        tgtlat,
                                        this->reflon_,
                                        this->reflat_,
                                        tgtx,
                                        tgty);
    auto tgthgt_g = tgthgt * hgt_to_gneg;

    arma::vec3 ltgt = {tgtx, tgty, tgthgt_g};

    auto tgtx_prev = 0.0;
    auto tgty_prev = 0.0;
    iagnt::InstagentUtilities::lonlat2xy(tgtlon_prev_,
                                        tgtlat_prev_,
                                        this->reflon_,
                                        this->reflat_,
                                        tgtx_prev,
                                        tgty_prev);

    const auto tgthgt_prev_g = tgthgt_prev_ * hgt_to_gneg;
    arma::vec3 ltgt_prev = {tgtx_prev, tgty_prev, tgthgt_prev_g};

    arma::vec3 Rtgt = {tgtx - tgtx_prev,
                       tgty - tgty_prev,
                       tgthgt_g - tgthgt_prev_ * hgt_to_gneg};

    arma::vec3 Vtgt = {0.0, 0.0, 0.0};

#if 1
    double tgt_sim_timestamp_dt = tgtsimtimestamp - tgtsimtimestamp_prev_;
    if (fabs(tgt_sim_timestamp_dt) > EPSILON_12) {
        Vtgt = Rtgt / tgt_sim_timestamp_dt;
    }
#else
    if (fabs(dt) > EPSILON_12) {
        Vtgt = Rtgt / dt;
    }
#endif

    const auto vicinity = fabs(this->agent()->stop_cond()->vicinity_distance());

    auto segment_distance = [](const arma::vec3& p0, const arma::vec3& p1, const arma::vec3& q)->double {
        const arma::vec3 d = p1 - p0;
        const double dd = arma::dot(d, d);
        if (dd <= EPSILON_20) {
            return arma::norm(q - p0, 2);
        }
        double t = arma::dot(q - p0, d) / dd;
        if (t < 0.0) t = 0.0;
        if (t > 1.0) t = 1.0;
        const arma::vec3 c = p0 + d * t;
        return arma::norm(q - c, 2);
    };

    const double dt_total = dt;
    int substeps = 1;
    if (m_max_internal_dt > EPSILON_12 && dt_total > m_max_internal_dt) {
        substeps = static_cast<int>(std::ceil(dt_total / m_max_internal_dt));
        if (substeps < 1) substeps = 1;
    }
    const double sub_dt = dt_total / static_cast<double>(substeps);

    arma::vec3 a = {0.0, 0.0, 0.0};
    for (int si = 0; si < substeps; ++si) {
        const double t = static_cast<double>(si + 1) * sub_dt;
        const arma::vec3 ltgt_i = ltgt_prev + Vtgt * t;

        const arma::vec3 R = ltgt_i - lcur;
        const double Rn = arma::norm(R, 2);
        // std:::cout << "Rn: " << Rn << std::endl;
        if (Rn < vicinity) {
            a_x = 0.0;
            a_y = 0.0;
            a_z = 0.0;
            this->agent()->set_speed(arma::norm(Vcur, 2));
            return iagnt::NavigationReturnByCloseEnough;
        }

        const arma::vec3 Vr = Vtgt - Vcur;
        const double R2 = arma::dot(R, R);
        if (!std::isfinite(Rn) || !is_finite_vec3(Vr) || !std::isfinite(R2)) {
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }
        if (R2 < EPSILON_20) {
            a_x = 0.0;
            a_y = 0.0;
            a_z = 0.0;
            this->agent()->set_speed(arma::norm(Vcur, 2));
            return iagnt::NavigationReturnByCloseEnough;
        }

        const arma::vec3 Omega = arma::cross(R, Vr) / R2;
        if (!is_finite_vec3(Omega)) {
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }

        if (arma::norm(Vcur, 2) < EPSILON_20) {
            m_last_dt = dt;
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }

        const double vcur_n = arma::norm(Vcur, 2);
        // if (substeps > 1) {
        //     const double Vc = std::max(0.0, -arma::dot(R, Vr) / std::max(Rn, EPSILON_20));
        //     a = (-N * Vc / vcur_n) * arma::cross(Vcur, Omega);
        // } else {
        //     a = (-N * arma::norm(Vr, 2) / vcur_n) * arma::cross(Vcur, Omega);
        // }
        a = (-N * arma::norm(Vr, 2) / vcur_n) * arma::cross(Vcur, Omega);
        if (!is_finite_vec3(a)) {
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }

        if (arma::norm(a, 2) > max_g) {
            a = a / arma::norm(a, 2) * max_g;
        }

        const arma::vec3 lcur0 = lcur;
        Vcur = Vcur + a * sub_dt;
        const arma::vec3 lcur1 = lcur + Vcur * sub_dt;
        if (!is_finite_vec3(Vcur) || !is_finite_vec3(lcur1)) {
            return iagnt::NavigationReturnByPursuerAlmostFreezed;
        }

        if (segment_distance(lcur0, lcur1, ltgt_i) < vicinity) {
            lcur = lcur1;
            a_x = a(0);
            a_y = a(1);
            a_z = a(2);
            this->agent()->set_speed(arma::norm(Vcur, 2));
            return iagnt::NavigationReturnByCloseEnough;
        }

        lcur = lcur1;
    }

    a_x = a(0);
    a_y = a(1);
    a_z = a(2);

    arma::vec3 LcurNew = lcur;

    auto nxtlon0 = 0.0;
    auto nxtlat0 = 0.0;
    iagnt::InstagentUtilities::xy2lonlat(LcurNew(0),
                                        LcurNew(1),
                                        this->reflon_,
                                        this->reflat_,
                                        nxtlon0,
                                        nxtlat0);

    const double nxthgt = LcurNew(2) * hgt_to_gneg;
    if (!is_valid_lla(nxtlon0, nxtlat0, nxthgt)) {
        return iagnt::NavigationReturnByPursuerAlmostFreezed;
    }

    this->curlon_prev_ = this->curlon_;
    this->curlat_prev_ = this->curlat_;
    this->curhgt_prev_ = this->curhgt_;
    this->curref_prev_ = this->curref_;
    this->curlon_ = nxtlon0;
    this->curlat_ = nxtlat0;
    this->curhgt_ = nxthgt;

    this->tgtlon_prev_ = tgtlon;
    this->tgtlat_prev_ = tgtlat;
    this->tgthgt_prev_ = tgthgt;
    this->tgtref_prev_ = tgtref;
    this->tgtsimtimestamp_prev_ = tgtsimtimestamp;

    this->a_x_prev_ = a_x;
    this->a_y_prev_ = a_y;
    this->a_z_prev_ = a_z;

    this->agent()->set_speed(arma::norm(Vcur, 2));

    auto tgt_now = ltgt;
    if (substeps > 1) {
        tgt_now = ltgt_prev + Vtgt * dt_total;
    }
    if (arma::norm(tgt_now - LcurNew, 2) < vicinity) {
        return iagnt::NavigationReturnByCloseEnough;
    }
    return iagnt::NavigationReturnIteratedGracefully;
}

QJsonObject iagnt_dynamics_pronav::build_runtime_last_tangent_waypoints()
{
    QJsonArray wpsja;

    // 提取最后两个点，构造一个短小的航路，作为过渡航路段
    iagnt::InstagentWaypointEx twp;
    twp.from_arma({curlon_prev_, curlat_prev_, curhgt_prev_, static_cast<double>(curref_prev_) , 0});
    QJsonObject wpjo;
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);
    twp.from_arma({curlon_, curlat_, curhgt_, static_cast<double>(curref_) , 100});
    twp.to_json_object(wpjo);
    wpsja.append(wpjo);

    iagnt::InstagentKeys k;
    QJsonObject wpsjo;
    wpsjo[k.key_waypoints] = wpsja;

    return wpsjo;
}

void iagnt_dynamics_pronav::update_runtime_major_waypoints(const QJsonObject &wpkjo)
{
    iagnt::InstagentKeys k;
    auto wpsja = iagnt::InstagentWaypointPack::extract_waypoint_array(wpkjo);
    // QJsonArray wpsja = wpkjo[k.key_waypoints].toArray();
    assert(wpsja.size() >= 2);
    if (wpsja.size() < 2) {
        return;
    }
    iagnt::SplineTaskPackage tp(nullptr);
    tp.load_waypoints(wpsja);
    iagnt::InstagentWaypointEx twp;

    tp.fetch_waypoint(0, twp);
    this->curlon_prev_ = twp.lon_;
    this->curlat_prev_ = twp.lat_;
    this->curhgt_prev_ = twp.hgt_;
    this->curref_prev_ = twp.ref_;

    // navigate(0, 120, 30, 100, 0, 0);
    // navigate(0, 120.01, 30.02, 100, 0, 10);

    //std::cout.precision(17);
    //std::cout<<"init prev +++++++++++"<<this->curlon_prev_<<" , "<<this->curlat_prev_<<" , "<<this->curhgt_prev_<<" , "<<this->curref_prev_<<std::endl;

    tp.fetch_waypoint(1, twp);
       // this->curlon_ = twp.lon_;
       // this->curlat_ = twp.lat_;
       // this->curhgt_ = twp.hgt_;
       // this->curref_ = twp.ref_;

    // The second tangent waypoint is the exact handover pose.  Keeping only
    // 0.1% of the incoming segment moves the agent backwards at the switch and
    // can reduce the initial velocity estimate to an unusable value.
    this->curlon_ = twp.lon_;
    this->curlat_ = twp.lat_;
    this->curhgt_ = twp.hgt_;
    this->curref_ = twp.ref_;


    //std::cout<<"init cur +++++++++++"<<this->curlon_<<" , "<<this->curlat_<<" , "<<this->curhgt_<<" , "<<this->curref_<<std::endl;
//    auto dist = iagnt::InstagentUtilities::lonlat_distance(this->curlon_, this->curlat_, this->curlon_prev_, this->curlat_prev_);

//    assert(fabs(dist) >= 1E-20 || fabs(this->curhgt_ - this->curhgt_prev_) >= 1E-20);

}

void iagnt_dynamics_pronav::prepare(QStringList &errors)
{
    Q_UNUSED(errors);

    navigate_iterations_ = NavigateIterationFlagRunning;
    m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET;
    m_has_navigation_target = false;
    navtype_ = iagnt::NavigationReturnIteratedGracefully;
    m_last_dt = 0.0;

    const auto &attitude = this->handover_attitude();
    roll_ = std::isfinite(attitude.handover_roll_) ? attitude.handover_roll_ : 0.0;
    pitch_ = std::isfinite(attitude.handover_pitch_) ? attitude.handover_pitch_ : 0.0;
    azimuth_ = std::isfinite(attitude.handover_azimuth_)
        ? iagnt::InstagentUtilities::canonical_direction_0_360(attitude.handover_azimuth_)
        : 0.0;
    roll_prev_ = roll_;
    pitch_prev_ = pitch_;
    azimuth_prev_ = azimuth_;

    // call base prepare function
    iagnt::DynamicsBase::prepare(errors);
}

bool iagnt_dynamics_pronav::is_navigating()
{
    return this->navigate_iterations_ >= NavigateIterationFlagRunning;
}

iagnt::NavigationReturnType iagnt_dynamics_pronav::navigate(const double &dt,
                                                            const double &tgtlon,
                                                            const double &tgtlat,
                                                            const double &tgthgt,
                                                            const int &tgtref,
                                                            const double &sim_timestamp)
{
    EASY_FUNCTION(profiler::colors::BlueGrey)

    Q_UNUSED(dt);
    if (!is_valid_lla(tgtlon, tgtlat, tgthgt) || !std::isfinite(sim_timestamp)) {
        return iagnt::NavigationReturnUndefined;
    }

    this->tgtlon_ = tgtlon;
    this->tgtlat_ = tgtlat;
    this->tgthgt_ = tgthgt;
    this->tgtref_ = tgtref;
    this->tgtsimtimestamp_ = sim_timestamp;
    if (!m_has_navigation_target) {
        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;
        this->tgtsimtimestamp_prev_ = sim_timestamp;
        this->reflon_ = tgtlon;
        this->reflat_ = tgtlat;
        this->refhgt_ = tgthgt;
        this->refref_ = tgtref;
        this->refsimtimestamp_ = sim_timestamp;
        m_has_navigation_target = true;
    }
    //std::cout.precision(17);
    //std::cout<<"update navigate ["<<this->tgtlon_<<" , "<<this->tgtlat_<<" , "<<this->tgthgt_<<" , "<<this->tgtref_<<" ts "<<this->tgtsimtimestamp_ <<", "<<navtype_<<std::endl;
    switch(m_bUpdateNavigateTgt)
    {
    case E_NAVIGATE_TARTEGT_PREPARE_FALG_RESET:m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE;break;
    case E_NAVIGATE_TARTEGT_PREPARE_FALG_ONE:m_bUpdateNavigateTgt = E_NAVIGATE_TARTEGT_PREPARE_FALG_TWO;break;
    default:break;
    }
    return navtype_;
}

bool iagnt_dynamics_pronav::advance_on_current_heading(const double &dt)
{
    if (!std::isfinite(dt) || dt <= EPSILON_12
        || !is_valid_lla(curlon_, curlat_, curhgt_)) {
        return false;
    }

    double speed = this->agent()->speed();
    if (!std::isfinite(speed) || speed <= EPSILON_12) {
        return false;
    }

    const double safe_pitch = std::isfinite(pitch_) ? pitch_ : 0.0;
    const double safe_azimuth = std::isfinite(azimuth_)
        ? iagnt::InstagentUtilities::canonical_direction_0_360(azimuth_)
        : 0.0;
    double next_lon = curlon_;
    double next_lat = curlat_;
    double next_hgt = curhgt_;
    iagnt::InstagentUtilities::translate_lon_lat_hgt(curlon_,
                                                     curlat_,
                                                     curhgt_,
                                                     speed * dt,
                                                     safe_pitch,
                                                     safe_azimuth,
                                                     next_lon,
                                                     next_lat,
                                                     next_hgt);
    if (!is_valid_lla(next_lon, next_lat, next_hgt)) {
        return false;
    }

    curlon_prev_ = curlon_;
    curlat_prev_ = curlat_;
    curhgt_prev_ = curhgt_;
    curref_prev_ = curref_;
    curlon_ = next_lon;
    curlat_ = next_lat;
    curhgt_ = next_hgt;
    roll_prev_ = roll_;
    pitch_prev_ = pitch_;
    azimuth_prev_ = azimuth_;
    roll_ = 0.0;
    pitch_ = safe_pitch;
    azimuth_ = safe_azimuth;
    return true;
}

void iagnt_dynamics_pronav::step(double &lon, double &lat, double &hgt, int &ref, double &roll, double &pitch, double &azimuth)
{
    const auto dt = this->agent()->runtime_delta_t();
    if (fabs(dt - 0.0) < EPSILON_7) {
        std::cout<<"------ error dt is zero ------ "<<this->agent()->instagent_id()<<" \n";
    }
    auto ok = false;

    auto tgtlon = this->tgtlon_;
    auto tgtlat = this->tgtlat_;
    auto tgthgt = this->tgthgt_;
    auto tgtref = this->tgtref_;
    auto tgtsimtimestamp = this->tgtsimtimestamp_;

    if (this->navigate_iterations_ == NavigateIterationFlagRunning)
    {
        // newly initialized guidance iterations, update the target previous positons

        this->a_x_prev_ = 0;
        this->a_y_prev_ = 0;
        this->a_z_prev_ = 0;

        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;
        this->tgtsimtimestamp_prev_ = tgtsimtimestamp;

        this->reflon_ = tgtlon;
        this->reflat_ = tgtlat;
        this->refhgt_ = tgthgt;
        this->refref_ = tgtref;
        this->refsimtimestamp_ = tgtsimtimestamp;

        this->navigate_iterations_++;
        //std::cout <<"NavigtionReturnIteratedGracefully 1111"<<std::endl;

        // return handover position
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;

        roll = this->roll_;
        pitch = this->pitch_;
        azimuth = this->azimuth_;

        {
            // apply the speed data from the last dynamics settings
            auto speed = this->agent()->speed();
            auto dist_cur_prev = speed * dt;

            // translate current position to previous position
            iagnt::InstagentUtilities::translate_lon_lat_hgt(lon,
                                                             lat,
                                                             hgt,
                                                             dist_cur_prev,
                                                             -pitch,
                                                             azimuth + 180.0,
                                                             this->curlon_prev_,
                                                             this->curlat_prev_,
                                                             this->curhgt_prev_);
        }
        navtype_ =iagnt:: NavigationReturnIteratedGracefully;
        m_last_dt = dt;
        return;
    }

    // Target actions run before the dynamics switch.  Consequently the new
    // plugin can spend at least one tick without a target, and an EW loss may
    // intentionally prevent all later target updates.  Preserve momentum on
    // the handover tangent instead of pinning the missile to the switch point.
    if (!m_has_navigation_target)
    {
        advance_on_current_heading(dt);
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;
        roll = this->roll_;
        pitch = this->pitch_;
        azimuth = this->azimuth_;
        this->navigate_iterations_++;
        navtype_ = iagnt::NavigationReturnIteratedGracefully;
        m_last_dt = dt;
        return;
    }

    if (navtype_ == iagnt::NavigationReturnByCloseEnough)
    {
        // newly initialized guidance iterations, update the target previous positons

        this->a_x_prev_ = 0;
        this->a_y_prev_ = 0;
        this->a_z_prev_ = 0;

        this->tgtlon_prev_ = tgtlon;
        this->tgtlat_prev_ = tgtlat;
        this->tgthgt_prev_ = tgthgt;
        this->tgtref_prev_ = tgtref;
        this->tgtsimtimestamp_prev_ = tgtsimtimestamp;

        this->reflon_ = tgtlon;
        this->reflat_ = tgtlat;
        this->refhgt_ = tgthgt;
        this->refref_ = tgtref;
        this->refsimtimestamp_ = tgtsimtimestamp;

        // CloseEnough is terminal for the current navigation leg. Leaving the
        // flag in the running range makes dyn_is_navigating() stay true forever,
        // so periodic scripts never receive the final non-navigating tick needed
        // to detonate or recycle a missed weapon at its last valid target point.
        this->navigate_iterations_ = NavigateIterationFlagExited;
        //std::cout <<"NavigtionReturnIteratedGracefully 1111"<<std::endl;

        // return handover position
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;

        roll = this->roll_;
        pitch = this->pitch_;
        azimuth = this->azimuth_;
        m_last_dt = dt;
        return;
    }

    // get current position
    auto curlon = 0.0;
    auto curlat =  0.0;
    auto curhgt = 0.0;
    auto curref = 0;

    double a_x_ = 0.0;
    double a_y_ = 0.0;
    double a_z_ = 0.0;

    //    QList<arma::vec5> wps;
    auto pronav_exited = this->get_new_aux_wps(dt,
                                               tgtlon,
                                               tgtlat,
                                               tgthgt,
                                               tgtref,
                                               tgtsimtimestamp,
                                               curlon,
                                               curlat,
                                               curhgt,
                                               curref,
                                               a_x_,
                                               a_y_,
                                               a_z_);

    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;


    if (pronav_exited == iagnt::NavigationReturnByPursuerAlmostFreezed)
    {
        advance_on_current_heading(dt);
        lon = this->curlon_;
        lat = this->curlat_;
        hgt = this->curhgt_;
        ref = this->curref_;
        roll = this->roll_;
        pitch = this->pitch_;
        azimuth = this->azimuth_;
        this->navigate_iterations_++;
        navtype_ = iagnt::NavigationReturnIteratedGracefully;
        m_last_dt = dt;
        return;
    }

    this->roll_prev_ = this->roll_;
    this->pitch_prev_ = this->pitch_;
    this->azimuth_prev_ = this->azimuth_;

    this->roll_ = 0.0;

    const double next_pitch = iagnt::InstagentUtilities::lonlat_pitch(this->curlon_prev_,
                                                    this->curlat_prev_,
                                                    this->curhgt_prev_,
                                                    this->curlon_,
                                                    this->curlat_,
                                                    this->curhgt_);
    const double next_azimuth = iagnt::InstagentUtilities::lonlat_azimuth(this->curlon_prev_,
                                                        this->curlat_prev_,
                                                        this->curlon_,
                                                        this->curlat_);
    if (std::isfinite(next_pitch)) {
        this->pitch_ = next_pitch;
    }
    if (std::isfinite(next_azimuth)) {
        this->azimuth_ = iagnt::InstagentUtilities::canonical_direction_0_360(next_azimuth);
    }

    roll = this->roll_;
    pitch = this->pitch_;
    azimuth = this->azimuth_;

    if (pronav_exited != iagnt::NavigationReturnIteratedGracefully) {
        // The Agent lifespan can transition to Exited immediately after this
        // step, so CloseEnough must publish the terminal navigation state now;
        // waiting for another dynamics step leaves dyn_is_navigating() stuck.
        if (pronav_exited == iagnt::NavigationReturnByCloseEnough) {
            this->navigate_iterations_ = NavigateIterationFlagExited;
        } else {
            this->navigate_iterations_++;
        }
        //std::cout <<"pronav_exited"<<std::endl;
        navtype_ = pronav_exited;
        m_last_dt = dt;
        return;
    }


#ifdef out_matplot
    lons_tgt.push_back(tgtlon);
    lats_tgt.push_back(tgtlat);
    hgts_tgt.push_back(tgthgt);

    lons_chs.push_back(curlon);
    lats_chs.push_back(curlat);
    hgts_chs.push_back(curhgt);
#endif


    this->navigate_iterations_++;
    //::cout <<"NavigtionReturnIteratedGracefully 333"<<std::endl;
    navtype_ = iagnt::NavigationReturnIteratedGracefully;

    m_last_dt = dt;
    return;
}

void iagnt_dynamics_pronav::position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->curlon_;
    lat = this->curlat_;
    hgt = this->curhgt_;
    ref = this->curref_;
}

void iagnt_dynamics_pronav::attitude(double &roll, double &pitch, double &azimuth)
{
    roll = this->roll_;
    pitch = this->pitch_;
    azimuth = this->azimuth_;
}

void iagnt_dynamics_pronav::prev_position(double& lon, double& lat, double& hgt, int& ref)
{
    lon = this->curlon_prev_;
    lat = this->curlat_prev_;
    hgt = this->curhgt_prev_;
    ref = this->curref_prev_;
}

void iagnt_dynamics_pronav::prev_attitude(double& roll, double& pitch, double& azimuth)
{
    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}


void iagnt_dynamics_pronav::quit()
{
    navigate_iterations_ = NavigateIterationFlagExited;
    m_has_navigation_target = false;

    // 务必在退出时抛出这个信号
    emit sig_dynamics_quit(QJsonObject());
}
