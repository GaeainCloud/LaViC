#include "LinearTaskPackage.h"
#include <algorithm>
#include <armadillo>
#include "InstagentGlobals.h"
#include "InstagentUtilities.h"
#include "head_define.h"

namespace iagnt {

LinearTaskPackage::LinearTaskPackage(QObject* parent)
    : TaskPackageBase(parent)
{

}

LinearTaskPackage::LinearTaskPackage(const LinearTaskPackage &other)
    : TaskPackageBase(other.parent())
{
    if(this == &other)
    {
        return;
    }

    // running indexes
    current_totals_ = other.current_totals_;
    summary_totals_ = other.summary_totals_;

     size_ = other.size_;

    auto_wps_lon_ = other.auto_wps_lon_;
    auto_wps_lat_ = other.auto_wps_lat_;
    auto_wps_hgt_ = other.auto_wps_hgt_;
    auto_wps_ref_ = other.auto_wps_ref_;
    auto_wps_t_ = other.auto_wps_t_;

    // interpolation vectors
    lnr_lon_ = other.lnr_lon_;
    lnr_lat_ = other.lnr_lat_;
    lnr_hgt_ = other.lnr_hgt_;
    lnr_ref_ = other.lnr_ref_;

    lnr_sgs_ = other.lnr_sgs_;

    // 上次数据
    lon_prev_ = other.lon_prev_;
    lat_prev_ = other.lat_prev_;
    hgt_prev_ = other.hgt_prev_;
    ref_prev_ = other.ref_prev_;

    // 上上次数据
    lon_prevprev_ = other.lon_prevprev_;
    lat_prevprev_ = other.lat_prevprev_;
    hgt_prevprev_ = other.hgt_prevprev_;
    ref_prevprev_ = other.ref_prevprev_;

    roll_prev_ = other.roll_prev_;
    pitch_prev_ = other.pitch_prev_;
    azimuth_prev_ = other.azimuth_prev_;

    m_bValid.store(other.m_bValid.load());

    linear_t_ = other.linear_t_;
}

LinearTaskPackage &LinearTaskPackage::operator=(const LinearTaskPackage &other)
{
    if(this == &other)
    {
        return *this;
    }
    // running indexes
    current_totals_ = other.current_totals_;
    summary_totals_ = other.summary_totals_;

    size_ = other.size_;

    auto_wps_lon_ = other.auto_wps_lon_;
    auto_wps_lat_ = other.auto_wps_lat_;
    auto_wps_hgt_ = other.auto_wps_hgt_;
    auto_wps_ref_ = other.auto_wps_ref_;
    auto_wps_t_ = other.auto_wps_t_;

    auto_wps_usx_ = other.auto_wps_usx_;
    auto_wps_spd_ = other.auto_wps_spd_;
    auto_wps_rll_ = other.auto_wps_rll_;
    auto_wps_pch_ = other.auto_wps_pch_;
    auto_wps_yaw_ = other.auto_wps_yaw_;
    auto_wps_ywx_ = other.auto_wps_ywx_;

    // interpolation vectors
    lnr_lon_ = other.lnr_lon_;
    lnr_lat_ = other.lnr_lat_;
    lnr_hgt_ = other.lnr_hgt_;
    lnr_ref_ = other.lnr_ref_;

    lnr_sgs_ = other.lnr_sgs_;

    lnr_usx_ = other.lnr_usx_;
    lnr_spd_ = other.lnr_spd_;
    lnr_rll_ = other.lnr_rll_;
    lnr_pch_ = other.lnr_pch_;
    lnr_yaw_ = other.lnr_yaw_;
    lnr_ywx_ = other.lnr_ywx_;

    // 上次数据
    lon_prev_ = other.lon_prev_;
    lat_prev_ = other.lat_prev_;
    hgt_prev_ = other.hgt_prev_;
    ref_prev_ = other.ref_prev_;

    // 上上次数据
    lon_prevprev_ = other.lon_prevprev_;
    lat_prevprev_ = other.lat_prevprev_;
    hgt_prevprev_ = other.hgt_prevprev_;
    ref_prevprev_ = other.ref_prevprev_;

    roll_prev_ = other.roll_prev_;
    pitch_prev_ = other.pitch_prev_;
    azimuth_prev_ = other.azimuth_prev_;

    m_bValid.store(other.m_bValid.load());
    linear_t_ = other.linear_t_;

    this->setParent(other.parent());
    return *this;
}

void LinearTaskPackage::prepare(QJsonObject settingsjo)
{
    if (is_single_waypoint() || this->auto_wps_t_.empty() || this->auto_wps_lon_.empty() || this->auto_wps_hgt_.empty() || this->auto_wps_ref_.empty()) {
        if(is_single_waypoint())
        {
                m_bValid.store(true);
        }
        return;
    }

    lnr_lon_ = arma::conv_to<arma::vec>::from(this->auto_wps_lon_);
    lnr_lat_ = arma::conv_to<arma::vec>::from(this->auto_wps_lat_);
    lnr_hgt_ = arma::conv_to<arma::vec>::from(this->auto_wps_hgt_);
    lnr_ref_ = arma::conv_to<arma::vec>::from(this->auto_wps_ref_);
    linear_t_   = arma::conv_to<arma::vec>::from(this->auto_wps_t_);
    lnr_sgs_ = linear_t_;

    lnr_usx_ = arma::conv_to<arma::vec>::from(this->auto_wps_usx_);
    lnr_spd_ = arma::conv_to<arma::vec>::from(this->auto_wps_spd_);
    lnr_rll_ = arma::conv_to<arma::vec>::from(this->auto_wps_rll_);
    lnr_pch_ = arma::conv_to<arma::vec>::from(this->auto_wps_pch_);
    lnr_yaw_ = arma::conv_to<arma::vec>::from(this->auto_wps_yaw_);
    lnr_ywx_ = arma::conv_to<arma::vec>::from(this->auto_wps_ywx_);

    auto interpt = [this](const double& t,
                          double& lon,
                          double& lat,
                          double& hgt,
                          double& ref){
        lon = iagnt::InstagentUtilities::barycentric_interpolation(linear_t_, lnr_lon_, t);
        lat = iagnt::InstagentUtilities::barycentric_interpolation(linear_t_, lnr_lat_, t);
        hgt = iagnt::InstagentUtilities::barycentric_interpolation(linear_t_, lnr_hgt_, t);
        ref = iagnt::InstagentUtilities::barycentric_interpolation(linear_t_, lnr_ref_, t);

    };

    double tlon_prvprv = 0.0;
    double tlat_prvprv = 0.0;
    double thgt_prvprv = 0.0;
    double tref_prvprv = 0.0;
    auto t = 0.0;
    interpt(t,
            tlon_prvprv,
            tlat_prvprv,
            thgt_prvprv,
            tref_prvprv);
    tref_prvprv = _get_nearest_ref(tref_prvprv);

    t =  + iagnt::extremely_small_dt;
    double tlon_prv = 0.0;
    double tlat_prv = 0.0;
    double thgt_prv = 0.0;
    double tref_prv = 0.0;
    interpt(t, tlon_prv, tlat_prv, thgt_prv, tref_prv);
    tref_prv = _get_nearest_ref(tref_prv);

    auto total_s = 0.0;

    this->lon_prev_ = tlon_prv;
    this->lat_prev_ = tlat_prv;
    this->hgt_prev_ = thgt_prv;
    this->ref_prev_ = tref_prv;

    this->lon_prevprev_ = tlon_prvprv; //
    this->lat_prevprev_ = tlat_prvprv; //
    this->hgt_prevprev_ = thgt_prvprv; //
    this->ref_prevprev_ = tref_prvprv; //

    lnr_sgs_(0) = 0.0;

    for (auto ipnt = 0, npnt = this->waypoint_size() - 1; ipnt < npnt; ++ipnt) {
        auto tlon_cur = this->auto_wps_lon_.at(ipnt);
        auto tlat_cur = this->auto_wps_lat_.at(ipnt);
        auto tlon_nxt = this->auto_wps_lon_.at(ipnt + 1);
        auto tlat_nxt = this->auto_wps_lat_.at(ipnt + 1);
        auto dll = InstagentUtilities::lonlat_distance(tlon_cur, tlat_cur, tlon_nxt, tlat_nxt);

        auto thgt_cur = this->auto_wps_hgt_.at(ipnt);
        auto thgt_nxt = this->auto_wps_hgt_.at(ipnt + 1);
        auto dht = fabs(thgt_cur - thgt_nxt);

        auto ds = sqrt(dll * dll + dht * dht);
        total_s += ds;
        lnr_sgs_(ipnt + 1) = total_s;
    }

    this->summary_totals_ = total_s;

    m_bValid.store(true);
}



void LinearTaskPackage::step(const double &v,
                             const double &dt,
                             double &lon,
                             double &lat,
                             double &hgt,
                             int &ref,
                             double &roll,
                             double &pitch,
                             double &azimuth)
{
    //lj 20240225 add
    if (fabs(v - 0.0) < EPSILON_7) {
        //一开始速度就为0
        if(fabs(current_totals() - 0.0) < EPSILON_7)
        {
            if (is_single_waypoint()) {
                position(lon, lat, hgt, ref);
                roll = 0.0;
                pitch = 0.0;
                azimuth = 0.0;
                return;
            }
            auto get_position =[&](const double s,
                                    double &lon,
                                    double &lat,
                                    double &hgt,
                                    int &ref)
            {
                barycentric_interpolate_(s,
                                         lon,
                                         lat,
                                         hgt,
                                         ref);
            };

            double lon_next;
            double lat_next;
            double hgt_next;
            int ref1;

            get_position(0.0, lon,lat,hgt,ref);
            get_position(0.01, lon_next,lat_next,hgt_next,ref1);

            // roll keeps constant for the moment
            roll = 0.0;

            // Compute the initial attitude in the same current-to-next
            // direction used by normal moving steps below.
            pitch = iagnt::InstagentUtilities::lonlat_pitch(lon,
                                                            lat,
                                                            hgt,
                                                            lon_next,
                                                            lat_next,
                                                            hgt_next);

            // get azimuth
            azimuth = iagnt::InstagentUtilities::lonlat_azimuth(lon,
                                                                lat,
                                                                lon_next,
                                                                lat_next);
            return;
        }
        else
        {
            lon = this->lon_prev_;
            lat = this->lat_prev_;
            hgt = this->hgt_prev_;
            ref = this->ref_prev_;

            roll = this->roll_prev_;
            pitch = this->pitch_prev_;
            azimuth = this->azimuth_prev_;
            return;
        }
    }


    if (is_single_waypoint()) {
        position(lon, lat, hgt, ref);
        return;
    }
    this->increment_current_totals(dt * v);
    position(lon, lat, hgt, ref);

    // roll keeps constant for the moment
    roll = 0.0;

    // compute pitch
    pitch = iagnt::InstagentUtilities::lonlat_pitch(this->lon_prev_,
                                                    this->lat_prev_,
                                                    this->hgt_prev_,
                                                    lon,
                                                    lat,
                                                    hgt);

    auto use_ext = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_,
                                                                        this->lnr_usx_,
                                                                        this->current_totals());
    use_ext = _get_nearest_useext(use_ext);

    if (use_ext == 0) {
        // get azimuth
        azimuth = iagnt::InstagentUtilities::lonlat_azimuth(this->lon_prev_,
                                                            this->lat_prev_,
                                                            lon,
                                                            lat);
    } else {
        azimuth = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_,
                                                                       this->lnr_ywx_,
                                                                       this->current_totals());
    }



    auto epsilon = 1E-20;
    arma::vec3 pos1 = {lon, lat, hgt};
    arma::vec3 pos2 = {this->lon_prev_, this->lat_prev_, this->hgt_prev_};

    if (arma::norm(pos1 - pos2) > epsilon) {

        this->lon_prevprev_ = this->lon_prev_;
        this->lat_prevprev_ = this->lat_prev_;
        this->hgt_prevprev_ = this->hgt_prev_;
        this->ref_prevprev_ = this->ref_prev_;

        this->lon_prev_ = lon;
        this->lat_prev_ = lat;
        this->hgt_prev_ = hgt;
        this->ref_prev_ = ref;
    }

    this->roll_prev_ = roll;
    this->pitch_prev_ = pitch;
    this->azimuth_prev_ = azimuth;
}

void LinearTaskPackage::step_prev(double& lon,
                       double& lat,
                       double&hgt,
                       int& ref,
                       double& roll,
                       double& pitch,
                       double& azimuth)
{
    lon = this->lon_prevprev_;
    lat = this->lat_prevprev_;
    hgt = this->hgt_prevprev_;
    ref = this->ref_prevprev_;

    roll = this->roll_prev_;
    pitch = this->pitch_prev_;
    azimuth = this->azimuth_prev_;
}

void LinearTaskPackage::prestep(const double &abss,
                                double &lon,
                                double &lat,
                                double &hgt,
                                int &ref)
{
    barycentric_interpolate_(abss,
                             lon,
                             lat,
                             hgt,
                             ref);
}



void LinearTaskPackage::position(double &lon, double &lat, double &hgt, int &ref)
{
    if (is_single_waypoint()) {
        lon = this->auto_wps_lon_[0];
        lat = this->auto_wps_lat_[0];
        hgt = this->auto_wps_hgt_[0];
        ref = this->auto_wps_ref_[0];
        return;
    }
    // A course-end step may overshoot summary_totals_ by up to speed * dt.
    // Position queries after completion must stay at the final waypoint rather
    // than extrapolating beyond the route.
    const double course_position = std::max(0.0,
                                            std::min(this->current_totals(),
                                                     this->summary_totals()));
    barycentric_interpolate_(course_position,
                             lon,
                             lat,
                             hgt,
                             ref);
}

void LinearTaskPackage::position_and_extended(double &lon, double &lat, double &hgt, int &ref, double &lonx, double &latx, double &hgtx, int &refx)
{
    //std::cout<<"position_and_extended by ----------------------------"<<this->current_totals() <<std::endl;
    barycentric_interpolate_(this->current_totals() + iagnt::small_dt,
                             lon,
                             lat,
                             hgt,
                             ref);

    barycentric_interpolate_(this->current_totals() + 2* iagnt::small_dt,
                             lonx,
                             latx,
                             hgtx,
                             refx);
}

void LinearTaskPackage::position_and_preenter(double &lonprv, double &latprv, double &hgtprv, int &refprv, double &lon0, double &lat0, double &hgt0, int &ref0)
{
    //std::cout<<"position_and_preenter by ----------------------------"<<this->current_totals() <<std::endl;
    barycentric_interpolate_( -iagnt::small_dt,
                             lonprv,
                             latprv,
                             hgtprv,
                             refprv);

    barycentric_interpolate_( -iagnt::extremely_small_dt,
                             lon0,
                             lat0,
                             hgt0,
                             ref0);
}

void LinearTaskPackage::refine_corners(const QJsonArray &wpja, QJsonArray &rwpja)
{
    auto ratio_set = [](double a, double b, double ratio){
        return a * (1 - ratio) + b * ratio;
    };

    rwpja = QJsonArray();

    if (wpja.size() > 0) {
        auto wpjaj = wpja.at(0).toArray();
        rwpja.append(wpjaj);   // append the wp1
    }

    const auto ratio1 = 0.01;
    const auto ratio2 = 0.99;
    for (auto j = 0, k = 1, nj = wpja.size();
         j < nj && k < nj;
         ++j, ++k) {

        // segment start point  e.g. // --- wp1
        auto wpjaj = wpja.at(j).toArray();

        auto jlo = wpjaj.at(0).toDouble();
        auto jla = wpjaj.at(1).toDouble();
        auto jhg = wpjaj.at(2).toDouble();
        auto jrf = wpjaj.at(3).toInt();
        auto jtm = wpjaj.at(4).toDouble();

        // segment end point    e.g. // --- wp2
        auto wpjak = wpja.at(k).toArray();

        auto klo = wpjak.at(0).toDouble();
        auto kla = wpjak.at(1).toDouble();
        auto khg = wpjak.at(2).toDouble();
        auto krf = wpjak.at(3).toInt();
        auto ktm = wpjak.at(4).toDouble();

        // ratio sets
        // scale ratio wp1 * 0.9 + wp2 * 0.1
        auto jk1lo = ratio_set(jlo, klo, ratio1);
        auto jk1la = ratio_set(jla, kla, ratio1);
        auto jk1hg = ratio_set(jhg, khg, ratio1);
        auto jk1rf = ratio_set(jrf, krf, ratio1);
        auto jk1tm = ratio_set(jtm, ktm, ratio1);
        rwpja.append(QJsonArray() << jk1lo
                                  << jk1la
                                  << jk1hg
                                  << jk1rf
                                  << jk1tm);

        // scale ratio wp1 * 0.1 + wp2 * 0.9
        auto jk2lo = ratio_set(jlo, klo, ratio2);
        auto jk2la = ratio_set(jla, kla, ratio2);
        auto jk2hg = ratio_set(jhg, khg, ratio2);
        auto jk2rf = ratio_set(jrf, krf, ratio2);
        auto jk2tm = ratio_set(jtm, ktm, ratio2);
        rwpja.append(QJsonArray() << jk2lo
                                  << jk2la
                                  << jk2hg
                                  << jk2rf
                                  << jk2tm);

        // append the e.g. wp2
        rwpja.append(wpjak);

    }
}

}
