#include "SplineTaskPackage.h"
#include "InstagentUtilities.h"
#include <algorithm>
#include <armadillo>
#include "InstagentGlobals.h"

#include "easy/profiler.h"
#include "head_define.h"
namespace iagnt {

SplineTaskPackage::SplineTaskPackage(QObject* parent, double typical_turning_radius)
    : TaskPackageBase(parent)
    , typical_turning_radius_(typical_turning_radius)
{

}

SplineTaskPackage::SplineTaskPackage(const SplineTaskPackage &other)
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

    typical_turning_radius_ = other.typical_turning_radius_;

    rebuilt_wps_lon_ = other.rebuilt_wps_lon_;
    rebuilt_wps_lat_ = other.rebuilt_wps_lat_;
    rebuilt_wps_hgt_ = other.rebuilt_wps_hgt_;
    rebuilt_wps_ref_ = other.rebuilt_wps_ref_;
    rebuilt_wps_sgs_ = other.rebuilt_wps_sgs_;

    rebuilt_wps_usx_ = other.rebuilt_wps_usx_;
    rebuilt_wps_spd_ = other.rebuilt_wps_spd_;
    rebuilt_wps_rll_ = other.rebuilt_wps_rll_;
    rebuilt_wps_pch_ = other.rebuilt_wps_pch_;
    rebuilt_wps_yaw_ = other.rebuilt_wps_yaw_;
    rebuilt_wps_ywx_ = other.rebuilt_wps_ywx_;

    spl_lon_ = other.spl_lon_;
    spl_lat_ = other.spl_lat_;
    spl_hgt_ = other.spl_hgt_;
    spl_ref_ = other.spl_ref_;
    virt_t_max_ = other.virt_t_max_;

    spl_usx_ = other.spl_usx_;
    spl_spd_ = other.spl_spd_;
    spl_rll_ = other.spl_rll_;
    spl_pch_ = other.spl_pch_;
    spl_yaw_ = other.spl_yaw_;
    spl_ywx_ = other.spl_ywx_;
}

SplineTaskPackage &SplineTaskPackage::operator=(const SplineTaskPackage &other)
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

    typical_turning_radius_ = other.typical_turning_radius_;

    rebuilt_wps_lon_ = other.rebuilt_wps_lon_;
    rebuilt_wps_lat_ = other.rebuilt_wps_lat_;
    rebuilt_wps_hgt_ = other.rebuilt_wps_hgt_;
    rebuilt_wps_ref_ = other.rebuilt_wps_ref_;
    rebuilt_wps_sgs_ = other.rebuilt_wps_sgs_;

    rebuilt_wps_usx_ = other.rebuilt_wps_usx_;
    rebuilt_wps_spd_ = other.rebuilt_wps_spd_;
    rebuilt_wps_rll_ = other.rebuilt_wps_rll_;
    rebuilt_wps_pch_ = other.rebuilt_wps_pch_;
    rebuilt_wps_yaw_ = other.rebuilt_wps_yaw_;
    rebuilt_wps_ywx_ = other.rebuilt_wps_ywx_;

    spl_lon_ = other.spl_lon_;
    spl_lat_ = other.spl_lat_;
    spl_hgt_ = other.spl_hgt_;
    spl_ref_ = other.spl_ref_;
    virt_t_max_ = other.virt_t_max_;

    spl_usx_ = other.spl_usx_;
    spl_spd_ = other.spl_spd_;
    spl_rll_ = other.spl_rll_;
    spl_pch_ = other.spl_pch_;
    spl_yaw_ = other.spl_yaw_;
    spl_ywx_ = other.spl_ywx_;

    this->setParent(other.parent());

    return *this;
}

void SplineTaskPackage::append_waypoint(const InstagentWaypointEx &wp)
{
    TaskPackageBase::append_waypoint(wp);

    if (wp.virt_t_ > this->virt_t_max_) {
        this->virt_t_max_ = wp.virt_t_;
    }
}

void SplineTaskPackage::prepare(QJsonObject settingsjo)
{    
    //EASY_FUNCTION(profiler::colors::Green)
    if (is_single_waypoint() || this->auto_wps_t_.empty() || this->auto_wps_lon_.empty() || this->auto_wps_hgt_.empty() || this->auto_wps_ref_.empty()) {
        if(is_single_waypoint())
        {
            m_bValid.store(true);
        }
        return;
    }

    {
        QWriteLocker locker(&spl_mutx);

        spl_lon_.make_spline(this->auto_wps_t_,this->auto_wps_lon_, cubic_spline::natural);
        spl_lon_.make_bins();

        spl_lat_.make_spline(this->auto_wps_t_,this->auto_wps_lat_, cubic_spline::natural);
        spl_lat_.make_bins();

        spl_hgt_.make_spline(this->auto_wps_t_,this->auto_wps_hgt_, cubic_spline::natural);
        spl_hgt_.make_bins();

        spl_ref_.make_spline(this->auto_wps_t_,this->auto_wps_ref_, cubic_spline::natural);
        spl_ref_.make_bins();

        spl_usx_.make_spline(this->auto_wps_t_,this->auto_wps_usx_, cubic_spline::natural);spl_usx_.make_bins();
        spl_spd_.make_spline(this->auto_wps_t_,this->auto_wps_spd_, cubic_spline::natural);spl_spd_.make_bins();
        spl_rll_.make_spline(this->auto_wps_t_,this->auto_wps_rll_, cubic_spline::natural);spl_rll_.make_bins();
        spl_pch_.make_spline(this->auto_wps_t_,this->auto_wps_pch_, cubic_spline::natural);spl_pch_.make_bins();
        spl_yaw_.make_spline(this->auto_wps_t_,this->auto_wps_yaw_, cubic_spline::natural);spl_yaw_.make_bins();
        spl_ywx_.make_spline(this->auto_wps_t_,this->auto_wps_ywx_, cubic_spline::natural);spl_ywx_.make_bins();

//        lnr_usx_ = arma::conv_to<arma::vec>::from(this->auto_wps_usx_);
//        lnr_spd_ = arma::conv_to<arma::vec>::from(this->auto_wps_spd_);
//        lnr_rll_ = arma::conv_to<arma::vec>::from(this->auto_wps_rll_);
//        lnr_pch_ = arma::conv_to<arma::vec>::from(this->auto_wps_pch_);
//        lnr_yaw_ = arma::conv_to<arma::vec>::from(this->auto_wps_yaw_);
//        lnr_ywx_ = arma::conv_to<arma::vec>::from(this->auto_wps_ywx_);

    }

    auto virt_dt = 0.05;
    auto t = 0.0;
    double tlon_prv = 0.0;
    double tlat_prv = 0.0;
    double thgt_prv = 0.0;
    int tref_prv = 0;

    double tusx_prv = 0.0;
    double tspd_prv = 0.0;
    double trll_prv = 0.0;
    double tpch_prv = 0.0;
    double tyaw_prv = 0.0;
    double tywx_prv = 0.0;
    {
        QWriteLocker locker(&spl_mutx);
        tlon_prv = spl_lon_(t);
        tlat_prv = spl_lat_(t);
        thgt_prv = spl_hgt_(t);
        tref_prv = _get_nearest_ref(spl_ref_(t));

        tusx_prv = spl_usx_(t);
        tspd_prv = spl_spd_(t);
        trll_prv = spl_rll_(t);
        tpch_prv = spl_pch_(t);
        tyaw_prv = spl_yaw_(t);
        tywx_prv = spl_ywx_(t);
    }
    auto total_s = 0.0;

    this->lon_prev_ = tlon_prv;
    this->lat_prev_ = tlat_prv;
    this->hgt_prev_ = thgt_prv;
    this->ref_prev_ = tref_prv;

    this->lon_prevprev_ = spl_lon_(t + iagnt::extremely_small_dt);
    this->lat_prevprev_ = spl_lat_(t + iagnt::extremely_small_dt);
    this->hgt_prevprev_ = spl_hgt_(t + iagnt::extremely_small_dt);
    this->ref_prevprev_ = _get_nearest_ref(spl_ref_(t + iagnt::extremely_small_dt));

    std::vector<double> finelos, finelas, finehgs, finetss;
    std::vector<int> finerfs;

    std::vector<double> fineusx, finespd, finerll, finepch, fineyaw, fineywx;

    finelos.push_back(tlon_prv);
    finelas.push_back(tlat_prv);
    finehgs.push_back(thgt_prv);
    finerfs.push_back(tref_prv);
    finetss.push_back(total_s);

    fineusx.push_back(tusx_prv);
    finespd.push_back(tspd_prv);
    finerll.push_back(trll_prv);
    finepch.push_back(tpch_prv);
    fineyaw.push_back(tyaw_prv);
    fineywx.push_back(tywx_prv);

    for (auto tvirt_t = virt_dt; tvirt_t < this->virt_t_max_; tvirt_t += virt_dt) {

        double tlon_cur = 0.0;
        double tlat_cur = 0.0;
        double thgt_cur = 0.0;
        int tref_cur = 0;

        double tusx_cur = 0.0;
        double tspd_cur = 0.0;
        double trll_cur = 0.0;
        double tpch_cur = 0.0;
        double tyaw_cur = 0.0;
        double tywx_cur = 0.0;
        {
            QWriteLocker locker(&spl_mutx);
            tlon_cur = spl_lon_(tvirt_t);
            tlat_cur = spl_lat_(tvirt_t);
            thgt_cur = spl_hgt_(tvirt_t);
            tref_cur = _get_nearest_ref(spl_ref_(tvirt_t));

            tusx_cur = spl_usx_(tvirt_t);
            tspd_cur = spl_spd_(tvirt_t);
            trll_cur = spl_rll_(tvirt_t);
            tpch_cur = spl_pch_(tvirt_t);
            tyaw_cur = spl_yaw_(tvirt_t);
            tywx_cur = spl_ywx_(tvirt_t);
        }

        // compute segment distance
        auto dll = InstagentUtilities::lonlat_distance(tlon_cur, tlat_cur, tlon_prv, tlat_prv);
        auto dht = fabs(thgt_cur - thgt_prv);
        auto ds = sqrt(dll * dll + dht * dht);
        total_s += ds;

        finelos.push_back(tlon_cur);
        finelas.push_back(tlat_cur);
        finehgs.push_back(thgt_cur);
        finerfs.push_back(tref_cur);
        finetss.push_back(total_s);

        fineusx.push_back(tusx_cur);
        finespd.push_back(tspd_cur);
        finerll.push_back(trll_cur);
        finepch.push_back(tpch_cur);
        fineyaw.push_back(tyaw_cur);
        fineywx.push_back(tywx_cur);

        // update previous lon,lat,hgt
        tlon_prv = tlon_cur;
        tlat_prv = tlat_cur;
        thgt_prv = thgt_cur;
        tref_prv = tref_cur;

        tusx_prv = tusx_cur;
        tspd_prv = tspd_cur;
        trll_prv = trll_cur;
        tpch_prv = tpch_cur;
        tyaw_prv = tyaw_cur;
        tywx_prv = tywx_cur;

    }

    this->summary_totals_ = total_s;

    // coarse control point size times 5 to refine
    auto in_use_size = this->size_ * 3;

    //    auto total_segsize = total_s / in_use_size;
    // total s increasing linear spaced
    arma::vec tsgs = arma::linspace<arma::vec>(0, total_s, in_use_size);

    // arma vec lo, la, hg, ss
    arma::vec vlos = arma::conv_to<arma::vec>::from(finelos);
    arma::vec vlas = arma::conv_to<arma::vec>::from(finelas);
    arma::vec vhgs = arma::conv_to<arma::vec>::from(finehgs);
    arma::vec vrfs = arma::conv_to<arma::vec>::from(finerfs);
    arma::vec vsss = arma::conv_to<arma::vec>::from(finetss);

    arma::vec vusx = arma::conv_to<arma::vec>::from(fineusx);
    arma::vec vspd = arma::conv_to<arma::vec>::from(finespd);
    arma::vec vrll = arma::conv_to<arma::vec>::from(finerll);
    arma::vec vpch = arma::conv_to<arma::vec>::from(finepch);
    arma::vec vyaw = arma::conv_to<arma::vec>::from(fineyaw);
    arma::vec vywx = arma::conv_to<arma::vec>::from(fineywx);

    // coarse lo, la, hg, ss
    arma::vec tlos = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vlos, tsgs);
    arma::vec tlas = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vlas, tsgs);
    arma::vec thgs = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vhgs, tsgs);
    arma::vec trfs = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vrfs, tsgs);

    arma::vec tusx = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vusx, tsgs);
    arma::vec tspd = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vspd, tsgs);
    arma::vec trll = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vrll, tsgs);
    arma::vec tpch = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vpch, tsgs);
    arma::vec tyaw = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vyaw, tsgs);
    arma::vec tywx = iagnt::InstagentUtilities::barycentric_interpolation(vsss, vywx, tsgs);


    // convert to std::vector and rebuild spline coeffs
    this->rebuilt_wps_lon_ = arma::conv_to<std::vector<double>>::from(tlos);
    this->rebuilt_wps_lat_ = arma::conv_to<std::vector<double>>::from(tlas);
    this->rebuilt_wps_hgt_ = arma::conv_to<std::vector<double>>::from(thgs);
    this->rebuilt_wps_ref_ = arma::conv_to<std::vector<double>>::from(trfs);
    this->rebuilt_wps_sgs_ = arma::conv_to<std::vector<double>>::from(tsgs);

    this->rebuilt_wps_usx_ = arma::conv_to<std::vector<double>>::from(tusx);
    this->rebuilt_wps_spd_ = arma::conv_to<std::vector<double>>::from(tspd);
    this->rebuilt_wps_rll_ = arma::conv_to<std::vector<double>>::from(trll);
    this->rebuilt_wps_pch_ = arma::conv_to<std::vector<double>>::from(tpch);
    this->rebuilt_wps_yaw_ = arma::conv_to<std::vector<double>>::from(tyaw);
    this->rebuilt_wps_ywx_ = arma::conv_to<std::vector<double>>::from(tywx);

    // update linear data
    this->lnr_lon_ = tlos;
    this->lnr_lat_ = tlas;
    this->lnr_hgt_ = thgs;
    this->lnr_ref_ = trfs;
    this->lnr_sgs_ = tsgs;

    this->lnr_usx_ = tusx;
    this->lnr_spd_ = tspd;
    this->lnr_rll_ = trll;
    this->lnr_pch_ = tpch;
    this->lnr_yaw_ = tyaw;
    this->lnr_ywx_ = tywx;

    {
        QWriteLocker locker(&spl_mutx);

        spl_lon_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_lon_, cubic_spline::natural);
        spl_lon_.make_bins();

        spl_lat_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_lat_, cubic_spline::natural);
        spl_lat_.make_bins();

        spl_hgt_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_hgt_, cubic_spline::natural);
        spl_hgt_.make_bins();

        spl_ref_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_ref_, cubic_spline::natural);
        spl_ref_.make_bins();

        spl_usx_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_usx_, cubic_spline::natural);spl_usx_.make_bins();
        spl_spd_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_spd_, cubic_spline::natural);spl_spd_.make_bins();
        spl_rll_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_rll_, cubic_spline::natural);spl_rll_.make_bins();
        spl_pch_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_pch_, cubic_spline::natural);spl_pch_.make_bins();
        spl_yaw_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_yaw_, cubic_spline::natural);spl_yaw_.make_bins();
        spl_ywx_.make_spline(rebuilt_wps_sgs_, rebuilt_wps_ywx_, cubic_spline::natural);spl_ywx_.make_bins();

    }

    m_bValid.store(true);
}


void SplineTaskPackage::reset()
{
    TaskPackageBase::reset();

    this->virt_t_max_ = 0;
}

void SplineTaskPackage::step(const double& v,
                             const double &dt,
                             double &lon,
                             double &lat,
                             double &hgt,
                             int &ref,
                             double& roll,
                             double& pitch,
                             double& azimuth)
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


    QMutexLocker locker(&m_step_mutex);
    if (is_single_waypoint()) {
        position(lon, lat, hgt, ref);
        return;
    }
    //    this->current_totals_ += dt * v;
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

void SplineTaskPackage::step_prev(double& lon,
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


void SplineTaskPackage::prestep(const double &abss,
                                double &lon,
                                double &lat,
                                double &hgt,
                                int &ref)
{
    lon = spl_lon_(abss);
    lat = spl_lat_(abss);
    hgt = spl_hgt_(abss);
    ref = _get_nearest_ref(spl_ref_(abss));
}

void SplineTaskPackage::position(double &lon, double &lat, double &hgt, int &ref)
{
    if (is_single_waypoint()) {
        lon = this->auto_wps_lon_[0];
        lat = this->auto_wps_lat_[0];
        hgt = this->auto_wps_hgt_[0];
        ref = this->auto_wps_ref_[0];
        return;
    }

    {
        QWriteLocker locker(&spl_mutx);
        // Keep a completed route pinned to its final waypoint.  Extrapolating
        // the spline after course-end can produce a transient invalid pose
        // before lifecycle cleanup releases the dynamics object.
        const double course_position = std::max(0.0,
                                                std::min(this->current_totals(),
                                                         this->summary_totals()));
        lon = spl_lon_(course_position);
        lat = spl_lat_(course_position);
        hgt = spl_hgt_(course_position);
        ref = _get_nearest_ref(spl_ref_(course_position));
    }
}

void SplineTaskPackage::position_and_extended(double &lon, double &lat, double &hgt, int &ref,
                                              double &lonx, double &latx, double &hgtx, int &refx)
{
    auto s = this->current_totals() + iagnt::small_dt;
    //std::cout<<"position_and_extended by ----------------------------"<<this->current_totals() <<std::endl;
    {
        QWriteLocker locker(&spl_mutx);
        lon = spl_lon_(s);
        lat = spl_lat_(s);
        hgt = spl_hgt_(s);
        ref = _get_nearest_ref(spl_ref_(s));

        auto sds = this->current_totals() + 2 * iagnt::small_dt;
        lonx = spl_lon_(sds);
        latx = spl_lat_(sds);
        hgtx = spl_hgt_(sds);
        refx = _get_nearest_ref(spl_ref_(sds));
    }

}

void SplineTaskPackage::position_and_preenter(double &lonprv,
                                              double &latprv,
                                              double &hgtprv,
                                              int &refprv,
                                              double &lon0,
                                              double &lat0,
                                              double &hgt0,
                                              int &ref0)
{
    std::cout<<"position_and_preenter by ----------------------------"<<this->current_totals() <<std::endl;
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

double SplineTaskPackage::typical_turning_radius() const
{
    return typical_turning_radius_;
}

void SplineTaskPackage::set_typical_turning_radius(double newTypical_turning_radius)
{
    typical_turning_radius_ = newTypical_turning_radius;
}

void SplineTaskPackage::refine_corners(const QJsonArray &wpja, QJsonArray &rwpja)
{
    auto ratio_set = [](double a, double b, double ratio){
        return a * (1 - ratio) + b * ratio;
    };



    /**
     *
     * e.g.
        [
            {
                "wpsCore" :             [
                    119.82588749907842,
                    24.587734035902187,
                    1200,
                    0,
                    0
                ]
            },                          // --- wp1
            {
                "wpsCore" :             [
                    119.55439911100399,
                    24.248289381060687,
                    1200,
                    0,
                    300
                ]
            },                          // --- wp2
            {
                "wpsCore" :             [
                    120.51068656750476,
                    23.644657964876984,
                    1200,
                    0,
                    600
                ]
            },                          // --- wp3
            {
                "wpsCore" :             [
                    120.75786256261654,
                    24.01161772117277,
                    1200,
                    0,
                    900
                ]
            },                          // --- wp4
            {
                "wpsCore" :             [
                    119.82588749907842,
                    24.587734035902187,
                    1200,
                    0,
                    1200
                ]
            },                          // --- wp5
            {
                "wpsCore" :             [
                    119.82588749907842,
                    24.587734035902187,
                    1200,
                    0,
                    1500
                ]
            }                         // --- wp6
        ]
     *
     */

    rwpja = QJsonArray();

    if (wpja.size() > 0) {
        auto wpjaj = wpja.at(0).toObject();
        rwpja.append(wpjaj);   // append the wp1
    }

    const auto ratio1 = 0.1;
    const auto ratio2 = 0.9;
    iagnt::InstagentWaypointEx twp;
    for (auto j = 0, k = 1, nj = wpja.size();
         j < nj && k < nj;
         ++j, ++k) {

        // segment start point  e.g. // --- wp1
        auto wpjoj = wpja.at(j).toObject();
        twp.from_json_object(wpjoj);

        auto jlo = twp.lon_;
        auto jla = twp.lat_;
        auto jhg = twp.hgt_;
        auto jrf = twp.ref_;
        auto jtm = twp.virt_t_;

        // segment end point    e.g. // --- wp2
        auto wpjok = wpja.at(k).toObject();
        twp.from_json_object(wpjok);

        auto klo = twp.lon_;
        auto kla = twp.lat_;
        auto khg = twp.hgt_;
        auto krf = twp.ref_;
        auto ktm = twp.virt_t_;

        // ratio sets
        // scale ratio wp1 * 0.9 + wp2 * 0.1
        auto jk1lo = ratio_set(jlo, klo, ratio1);
        auto jk1la = ratio_set(jla, kla, ratio1);
        auto jk1hg = ratio_set(jhg, khg, ratio1);
        auto jk1rf = ratio_set(jrf, krf, ratio1);
        auto jk1tm = ratio_set(jtm, ktm, ratio1);

        twp.from_arma({jk1lo,
                       jk1la,
                       jk1hg,
                       jk1rf,
                       jk1tm});
        QJsonObject jk1tempjo;
        twp.to_json_object(jk1tempjo);
        rwpja.append(jk1tempjo);

        // scale ratio wp1 * 0.1 + wp2 * 0.9
        auto jk2lo = ratio_set(jlo, klo, ratio2);
        auto jk2la = ratio_set(jla, kla, ratio2);
        auto jk2hg = ratio_set(jhg, khg, ratio2);
        auto jk2rf = ratio_set(jrf, krf, ratio2);
        auto jk2tm = ratio_set(jtm, ktm, ratio2);
        twp.from_arma({jk2lo,
                       jk2la,
                       jk2hg,
                       jk2rf,
                       jk2tm});
        QJsonObject jk2tempjo;
        twp.to_json_object(jk2tempjo);
        rwpja.append(jk2tempjo);

        // append the e.g. wp2
        rwpja.append(wpjok);

    }


}

int SplineTaskPackage::_get_nearest_ref(double dref)
{
    return dref < 0.5 ? 0 : 1;
}


}
