#include "TaskPackageBase.h"
#include "InstagentUtilities.h"

namespace iagnt {

TaskPackageBase::TaskPackageBase(QObject* parent)
    : QObject(nullptr)
    , summary_totals_(0.0)
{
    m_bValid.store(false);
}

void TaskPackageBase::alloc_waypoint_size(int isize)
{
    this->auto_wps_lon_.reserve(isize);
    this->auto_wps_lat_.reserve(isize);
    this->auto_wps_hgt_.reserve(isize);
    this->auto_wps_ref_.reserve(isize);
    this->auto_wps_t_  .reserve(isize);

    this->auto_wps_usx_.reserve(isize);
    this->auto_wps_spd_.reserve(isize);
    this->auto_wps_rll_.reserve(isize);
    this->auto_wps_pch_.reserve(isize);
    this->auto_wps_yaw_.reserve(isize);
    this->auto_wps_ywx_.reserve(isize);
}

void TaskPackageBase::append_waypoint(const InstagentWaypointEx &wp)
{
    this->auto_wps_lon_.push_back(wp.lon_);
    this->auto_wps_lat_.push_back(wp.lat_);
    this->auto_wps_hgt_.push_back(wp.hgt_);
    this->auto_wps_ref_.push_back(wp.ref_);
    this->auto_wps_t_  .push_back(wp.virt_t_);

    this->auto_wps_usx_.push_back(wp.use_extension_);
    this->auto_wps_spd_.push_back(wp.speed_);
    this->auto_wps_rll_.push_back(wp.roll_);
    this->auto_wps_pch_.push_back(wp.pitch_);
    this->auto_wps_yaw_.push_back(wp.yaw_);
    this->auto_wps_ywx_.push_back(wp.yawex_);
}

void TaskPackageBase::fetch_waypoint(const int iwp, InstagentWaypointEx &wp)
{
    wp.lon_ = this->auto_wps_lon_.at(iwp);
    wp.lat_ = this->auto_wps_lat_.at(iwp);
    wp.hgt_ = this->auto_wps_hgt_.at(iwp);
    wp.ref_ = this->auto_wps_ref_.at(iwp);
    wp.virt_t_   = this->auto_wps_t_.at(iwp);

    wp.use_extension_ = this->auto_wps_usx_.at(iwp);
    wp.speed_ = this->auto_wps_spd_.at(iwp);
    wp.roll_ = this->auto_wps_rll_.at(iwp);
    wp.pitch_ = this->auto_wps_pch_.at(iwp);
    wp.yaw_ = this->auto_wps_yaw_.at(iwp);
    wp.yawex_ = this->auto_wps_ywx_.at(iwp);
}

void TaskPackageBase::load_waypoints(const QJsonArray &wpja)
{
    clear();
    reset();
    for (auto j = 0, nj = wpja.size(); j < nj; ++j) {
        auto wpjo0 = wpja.at(j).toObject();
        iagnt::InstagentWaypointEx wp;
        wp.from_json_object(wpjo0);
        this->append_waypoint(wp);
    }
    this->set_waypoint_size(wpja.size());
    //    this->current_totals_ = 0.0;
    this->set_current_totals(0.0);
}

bool TaskPackageBase::is_single_waypoint()
{
    return waypoint_size() == 1;
}

void TaskPackageBase::clear()
{
    this->set_current_totals(0.0);
    this->summary_totals_ = 0.0;
    this->m_bValid.store(false);
    this->size_ = 0;
    this->auto_wps_lon_.clear();
    this->auto_wps_lat_.clear();
    this->auto_wps_hgt_.clear();
    this->auto_wps_ref_.clear();
    this->auto_wps_t_.clear();

    this->auto_wps_usx_.clear();
    this->auto_wps_spd_.clear();
    this->auto_wps_rll_.clear();
    this->auto_wps_pch_.clear();
    this->auto_wps_yaw_.clear();
    this->auto_wps_ywx_.clear();
}

void TaskPackageBase::reset()
{
    this->set_current_totals(0.0);
}

int TaskPackageBase::waypoint_size() const
{
    return size_;
}

void TaskPackageBase::set_waypoint_size(int sz)
{
    size_ = sz;
}

double TaskPackageBase::summary_totals() const
{
    return summary_totals_;
}


void TaskPackageBase::set_current_totals(double new_current_totals)
{
    current_totals_ = new_current_totals;
}

double TaskPackageBase::current_totals() const
{
    return current_totals_;
}

void TaskPackageBase::increment_current_totals(double delta_total)
{
    this->current_totals_ += delta_total;
}

bool TaskPackageBase::overshoot()
{
    return this->current_totals() > this->summary_totals();
}

void TaskPackageBase::prev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prev_;
    lat = this->lat_prev_;
    hgt = this->hgt_prev_;
    ref = this->ref_prev_;
}

void TaskPackageBase::prevprev_position(double &lon, double &lat, double &hgt, int &ref)
{
    lon = this->lon_prevprev_;
    lat = this->lat_prevprev_;
    hgt = this->hgt_prevprev_;
    ref = this->ref_prevprev_;
}

bool TaskPackageBase::isValid()
{
    return m_bValid.load();
}

bool TaskPackageBase::is_head_tail_connected(double epsilon)
{
    if (this->waypoint_size() <= 1) {
        return false;
    }

    // 1st waypoint
    double lon1 = this->auto_wps_lon_.at(0);
    double lat1 = this->auto_wps_lat_.at(0);
    double hgt1 = this->auto_wps_hgt_.at(0);
    int ref1 = this->auto_wps_ref_.at(0);

    // last waypoint
    double lon2 = this->auto_wps_lon_.at(this->waypoint_size() - 1);
    double lat2 = this->auto_wps_lat_.at(this->waypoint_size() - 1);
    double hgt2 = this->auto_wps_hgt_.at(this->waypoint_size() - 1);
    int ref2 = this->auto_wps_ref_.at(this->waypoint_size() - 1);

    auto lonlatdist = iagnt::InstagentUtilities::lonlat_distance(lon1, lat1, lon2, lat2);
    auto hgt_dist = std::abs(hgt1 - hgt2);
    auto dist = std::sqrt(lonlatdist * lonlatdist + hgt_dist * hgt_dist);
    return dist < fabs(epsilon);
}

void TaskPackageBase::prestep(const double &abss,
                              double &lon,
                              double &lat,
                              double &hgt,
                              int &ref)
{

}

void TaskPackageBase::position(const double abss,
                               double &lon,
                               double &lat,
                               double &hgt,
                               int &ref)
{

}

int TaskPackageBase::_get_nearest_ref(double dref)
{
    return dref < 0.5 ? 0 : 1;
}

int TaskPackageBase::_get_nearest_useext(double duseext)
{
    if (duseext > 0.0 && duseext <= 1.0) {
        return 1;
    } else {
        return 0;
    }
}

void TaskPackageBase::barycentric_interpolate_(const double s,
                                               double &lon,
                                               double &lat,
                                               double &hgt,
                                               int &ref)
{
    // A one-point course is valid, but prepare() intentionally skips building
    // the interpolation vectors for it. Reading lnr_*[0] in that state
    // dereferences a null Armadillo buffer. Use the original waypoint storage,
    // which is the authoritative source for this special case.
    if (this->is_single_waypoint()) {
        if (auto_wps_lon_.empty() || auto_wps_lat_.empty()
            || auto_wps_hgt_.empty() || auto_wps_ref_.empty()) {
            return;
        }
        lon = auto_wps_lon_.front();
        lat = auto_wps_lat_.front();
        hgt = auto_wps_hgt_.front();
        ref = _get_nearest_ref(auto_wps_ref_.front());
        return;
    }

    const auto sampleCount = this->lnr_sgs_.n_elem;
    if (sampleCount < 2
        || this->lnr_lon_.n_elem != sampleCount
        || this->lnr_lat_.n_elem != sampleCount
        || this->lnr_hgt_.n_elem != sampleCount
        || this->lnr_ref_.n_elem != sampleCount) {
        // An empty or partially prepared course must preserve the caller's
        // current pose instead of entering interpolation with invalid buffers.
        return;
    }

    auto interpt = [this](const double& s,
                          double& lon,
                          double& lat,
                          double& hgt,
                          double& ref){

        lon = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_, this->lnr_lon_, s);
        lat = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_, this->lnr_lat_, s);
        hgt = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_, this->lnr_hgt_, s);
        ref = iagnt::InstagentUtilities::barycentric_interpolation(this->lnr_sgs_, this->lnr_ref_, s);

    };
    auto dref = 0.0;
    interpt(s, lon, lat, hgt, dref);
    ref = _get_nearest_ref(dref);
}

}

