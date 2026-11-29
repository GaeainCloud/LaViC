#include "InstagentWaypointPack.h"
#include "InstagentCommon.h"
#include "InstagentGlobals.h"
#include "InstagentWaypoint.h"
#include "Instagent.h"
#include "InstagentGlobals.h"
#include "InstagentWaypointEx.h"
#include "InstagentUtilities.h"

namespace iagnt {

InstagentWaypointPack::InstagentWaypointPack(Instagent *agent, QObject *parent)
    : QObject(nullptr)
    , agent_{agent}
    , wpsKey_(QString("wps_%1").arg(iagnt::InstagentCommon::generate_random_string()))
{

}

InstagentWaypointPack::~InstagentWaypointPack()
{
    DELETELATER_CONTAINER_LIST(this->wps_);
}

void InstagentWaypointPack::from_json(const QJsonObject &json)
{
    InstagentWaypointsKeys k;
    this->wpsKey_ = json[k.key_wpsKey].toString();
    this->wpsUsage_ = json[k.key_wpsUsage].toString();
    this->wpsKeyword_ = json[k.key_wpsKeyword].toString();
    this->wpsFrame_ = static_cast<POSITION_FRAME>(json[k.key_wpsFrame].toInt());

    DELETELATER_CONTAINER_LIST(this->wps_);
    this->wps_.clear();
    this->wpsGenPois_.clear();
    this->wpsGenFences_.clear();

    auto awps = json[k.key_wps].toArray();
    for (auto i = 0; i < awps.size(); ++i) {
        auto wp = new InstagentWaypointEx(nullptr);
        if (awps.at(i).isObject()) {
            wp->from_json_object(awps.at(i).toObject());
            this->wps_.append(wp);
        }
    }
    auto apois = json[k.key_wpsGenPois].toArray();
    for (auto i = 0; i < apois.size(); ++i) {
        this->wpsGenPois_.append(apois.at(i).toString());
    }
    auto afences = json[k.key_wpsGenFences].toArray();
    for (auto i = 0; i < afences.size(); ++i) {
        this->wpsGenFences_.append(afences.at(i).toString());
    }
    this->wpsPathPlanner_ = json[k.key_wpsPathPlanner].toString();
    this->wpsGenTimeConsumed_ = json[k.key_wpsGenTimeConsumed].toDouble();



    auto wpsTkja = json[k.key_wpsTalk].toArray();
    this->wpsTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(wpsTkja);

}

void InstagentWaypointPack::to_json(QJsonObject &tjson)
{
    QJsonObject json;
    InstagentWaypointsKeys k;
    json[k.key_wpsKey] = this->wpsKey_;
    json[k.key_wpsUsage] = this->wpsUsage_;
    json[k.key_wpsKeyword] = this->wpsKeyword_;
    json[k.key_wpsFrame] = static_cast<int>(this->wpsFrame_);
    QJsonArray awps;
    for (auto i = 0; i < this->wps_.size(); ++i) {
        QJsonObject awp;
        this->wps_[i]->to_json_object(awp);
        awps.append(awp);
    }
    json[k.key_wps] = awps;
    QJsonArray apois;
    for (auto i = 0; i < this->wpsGenPois_.size(); ++i) {
        apois.append(this->wpsGenPois_.at(i));
    }
    json[k.key_wpsGenPois] = apois;
    QJsonArray afences;
    for (auto i = 0; i < this->wpsGenFences_.size(); ++i) {
        afences.append(this->wpsGenFences_.at(i));
    }
    json[k.key_wpsGenFences] = afences;
    json[k.key_wpsPathPlanner] = this->wpsPathPlanner_;
    json[k.key_wpsGenTimeConsumed] = this->wpsGenTimeConsumed_;

    json[k.key_wpsTalk] = iagnt::InstagentCommon::stringlist_to_json_array(this->wpsTalk_);

    tjson = json;

}

QString InstagentWaypointPack::wpsUsage() const
{
    return wpsUsage_;
}

void InstagentWaypointPack::setWpsUsage(const QString &newWpsUsage)
{
    wpsUsage_ = newWpsUsage;
}

QString InstagentWaypointPack::wpsKeyword() const
{
    return wpsKeyword_;
}

void InstagentWaypointPack::setWpsKeyword(const QString &newWpsKeyword)
{
    wpsKeyword_ = newWpsKeyword;
}

POSITION_FRAME InstagentWaypointPack::wpsFrame() const
{
    return wpsFrame_;
}

void InstagentWaypointPack::setWpsFrame(const POSITION_FRAME &newWpsFrame)
{
    wpsFrame_ = newWpsFrame;
}

QList<InstagentWaypointEx*> InstagentWaypointPack::wps() const
{
    return wps_;
}

void InstagentWaypointPack::setWps(const QList<InstagentWaypointEx*> &newWps)
{
    wps_ = newWps;
}

void InstagentWaypointPack::setWps(const QJsonArray &wpsja)
{
    DELETELATER_CONTAINER_LIST(wps_);
    wps_.clear();
    for (auto iwp = 0, nwp = wpsja.size(); iwp < nwp; ++iwp) {
        auto wpjo = wpsja.at(iwp).toObject();
        auto wp = new InstagentWaypointEx(nullptr);
        wp->from_json_object(wpjo);
        wps_.append(wp);

    }
}

void InstagentWaypointPack::appendWps(const QList<InstagentWaypointEx *> &newWps)
{
    wps_.append(newWps);
}

void InstagentWaypointPack::appendWps(const QJsonArray &wpsja)
{
    for (auto iwp = 0, nwp = wpsja.size(); iwp < nwp; ++iwp) {
        auto wpjo = wpsja.at(iwp).toObject();
        auto wp = new InstagentWaypointEx(nullptr);
        wp->from_json_object(wpjo);
        wps_.append(wp);
    }
}

QStringList InstagentWaypointPack::wpsGenPois() const
{
    return wpsGenPois_;
}

void InstagentWaypointPack::setWpsGenPois(const QStringList &newWpsGenPois)
{
    wpsGenPois_ = newWpsGenPois;
}

QStringList InstagentWaypointPack::wpsGenFences() const
{
    return wpsGenFences_;
}

void InstagentWaypointPack::setWpsGenFences(const QStringList &newWpsGenFences)
{
    wpsGenFences_ = newWpsGenFences;
}

QString InstagentWaypointPack::wpsPathPlanner() const
{
    return wpsPathPlanner_;
}

void InstagentWaypointPack::setWpsPathPlanner(const QString &newWpsPathPlannerServiceName)
{
    wpsPathPlanner_ = newWpsPathPlannerServiceName;
}

double InstagentWaypointPack::wpsGenTimeConsumed() const
{
    return wpsGenTimeConsumed_;
}

void InstagentWaypointPack::setWpsGenTimeConsumed(double newWpsGenTimeConsumed)
{
    wpsGenTimeConsumed_ = newWpsGenTimeConsumed;
}

QString InstagentWaypointPack::wpsKey() const
{
    return wpsKey_;
}

QString InstagentWaypointPack::wpsSourceAgentId() const
{
    return wpsSourceAgentId_;
}

void InstagentWaypointPack::setWpsSourceAgentId(const QString &newWpsSourceAgentId)
{
    wpsSourceAgentId_ = newWpsSourceAgentId;
}

void InstagentWaypointPack::bind_agent_if_agent_null(Instagent *agent)
{
    if (!this->agent_) {
        this->agent_ = agent;
    }
}

QJsonObject InstagentWaypointPack::build_default_wpk_by_agent(Instagent* agent,
                                                              const QString& keyword,
                                                              const QString& usage,
                                                              const POSITION_FRAME& frame,
                                                              const QJsonArray& wpsja,
                                                              const QStringList& pois,
                                                              const QStringList& fences,
                                                              const QString& pathplanner,
                                                              const double timeConsumption)
{
    InstagentWaypointPack wpk(agent, nullptr);
    wpk.setWpsKeyword(keyword);
    wpk.setWpsUsage(usage);
    wpk.setWpsFrame(frame);
    wpk.setWps(wpsja);

    {
        // all exist
        auto poikeys_all_exist = true;
        for (auto poikey : pois) {
            auto poi = agent->poi_or_null(poikey);
            if (poi) {
                poikeys_all_exist = poikeys_all_exist && true;
            }
        }
        if (poikeys_all_exist) {
            wpk.setWpsGenPois(pois);
        }
    }

    {
        auto rschdlr = agent->rscheduler_or_null(pathplanner);
        if (rschdlr) {
            wpk.setWpsPathPlanner(pathplanner);
        }
    }

    wpk.setWpsGenTimeConsumed(timeConsumption);

    QJsonObject wpkjo;
    wpk.to_json(wpkjo);

    return wpkjo;
}

QJsonObject InstagentWaypointPack::build_default_wpk_by_agent(Instagent *agent,
                                                              const QString &keyword,
                                                              const QString &usage,
                                                              const POSITION_FRAME &frame,
                                                              const QJsonArray &wpsja)
{
    return build_default_wpk_by_agent(agent,
                                      keyword,
                                      usage,
                                      frame,
                                      wpsja,
                                      QStringList(),
                                      QStringList(),
                                      QString(),
                                      0.0);
}

QJsonArray InstagentWaypointPack::extract_waypoint_array(const QJsonObject &wpkjo)
{
    iagnt::InstagentKeys c;
    QJsonArray wpja;
    if (wpkjo.contains(c.key_waypoints) && wpkjo.value(c.key_waypoints).isArray()) {
        wpja = wpkjo.value(c.key_waypoints).toArray();
    }

    iagnt::InstagentWaypointsKeys cc;
    if (wpkjo.contains(cc.key_wps) && wpkjo.value(cc.key_wps).isArray()) {
        wpja = wpkjo.value(cc.key_wps).toArray();
    }

    return wpja;
}

void InstagentWaypointPack::move_onsite(const double& onsite_new_longitude,
                                        const double& onsite_new_latitude,
                                        const double& onsite_new_heading,
                                        const double& target_longitude,
                                        const double& target_latitude,
                                        InstagentWaypointPack &wpk,
                                        bool align_course_to_target)
{
    Q_UNUSED(onsite_new_heading)

    if (wpk.wps_.isEmpty()) {
        return;
    }
    if (wpk.wps_.size() == 1) {
        // if wpk has only one wp, then move the wp to the onsite
        wpk.wps_[0]->lon_ = onsite_new_longitude;
        wpk.wps_[0]->lat_ = onsite_new_latitude;
        return;
    }

    auto& wp0 = wpk.wps_.first();
    auto clon = wp0->lon_;
    auto clat = wp0->lat_;
    if (fabs(clon - onsite_new_longitude) < 1E-12
        &&
        fabs(clat - onsite_new_latitude) < 1E-12) {
        return;
    }

    // get the 1st wp in wpk
    auto& wp1_old = wpk.wps_.first();
    auto& wp2_old = wpk.wps_.last();

    double wpk_heading_old = iagnt::InstagentUtilities::lonlat_direction(wp1_old->lon_,
                                                              wp1_old->lat_,
                                                              wp2_old->lon_,
                                                              wp2_old->lat_);

    double wpk_heading_final = wpk_heading_old;

    if (align_course_to_target)
    {
        wpk_heading_final = iagnt::InstagentUtilities::lonlat_direction(onsite_new_longitude,
                                                                        onsite_new_latitude,
                                                                        target_longitude,
                                                                        target_latitude);
    }

    // record all the distance and heading by the segments of wpk
    QList<double> distances;
    QList<double> headings;
    for (auto i = 0; i < wpk.wps_.size() - 1; ++i) {
        auto& wp1 = wpk.wps_[i];
        auto& wp2 = wpk.wps_[i + 1];
        auto distance = iagnt::InstagentUtilities::lonlat_distance(wp1->lon_,
                                                                   wp1->lat_,
                                                                   wp2->lon_,
                                                                   wp2->lat_);
        auto heading = iagnt::InstagentUtilities::lonlat_direction(wp1->lon_,
                                                                  wp1->lat_,
                                                                  wp2->lon_,
                                                                  wp2->lat_);
        distances.append(distance);
        headings.append(heading - wpk_heading_old + wpk_heading_final);
    }

    // make the translation
    // the initial reference point
    auto reflon0 = onsite_new_longitude;
    auto reflat0 = onsite_new_latitude;

    for (auto i = 0; i < wpk.wps_.size(); ++i) {
        if (i == 0) {
            // update the lon lat by the new onsite
            wpk.wps_[i]->lon_ = reflon0;
            wpk.wps_[i]->lat_ = reflat0;
        } else {
            auto distance = distances[i - 1];
            auto heading = headings[i - 1];
            iagnt::InstagentUtilities::translate_lon_lat(reflon0,
                                                        reflat0,
                                                        distance,
                                                        heading,
                                                        wpk.wps_[i]->lon_,
                                                        wpk.wps_[i]->lat_);
            // update the reference point
            reflon0 = wpk.wps_[i]->lon_;
            reflat0 = wpk.wps_[i]->lat_;
        }
        
    }

//    if (wpk.wps_.size() < 2) {
//        return;
//    }
//    // make the orientation to the agent heading direction
//    // get the wpk direction
//    double wpk_heading = 0.0;
//    // get the 1st wp in wpk
//    auto& wp1 = wpk.wps_.first();
//    auto& wp2 = wpk.wps_.last();

//    if (fabs(target_longitude - 0.0) < 1E-12 &&
//        fabs(target_latitude - 0.0) < 1E-12)
//    {
//        // get the last wp in wpk
//        // get the direction
//        wpk_heading = iagnt::InstagentUtilities::lonlat_direction(wp1->lon_,
//                                                                       wp1->lat_,
//                                                                       wp2->lon_,
//                                                                       wp2->lat_);
//    }
//    else
//    {
//        wpk_heading = wpk_heading_final;
//    }

//#if 1
//    double onsite_new_heading_ = iagnt::InstagentUtilities::lonlat_direction(wp1->lon_,
//                                                                  wp1->lat_,
//                                                                  wp2->lon_,
//                                                                  wp2->lat_);
//#else
//    double onsite_new_heading_ = onsite_new_heading;
//#endif
//    // get the heading difference
//    auto heading_diff = wpk_heading /*- onsite_new_heading_*/;

    // rotate the wpk
    //20240607 lj
//    for (auto& wp : wpk.wps_) {
//        iagnt::InstagentUtilities::rotate_lon_lat(onsite_new_longitude,
//                                                  onsite_new_latitude,
//                                                  wp->lon_,
//                                                  wp->lat_,
//                                                  180,
//                                                  wp->lon_,
//                                                  wp->lat_);
//    }
}

QStringList InstagentWaypointPack::wpsTalk() const
{
    return wpsTalk_;
}

void InstagentWaypointPack::setWpsTalk(const QStringList &newWpsTalk)
{
    wpsTalk_ = newWpsTalk;
}

//void InstagentWaypointPack::setWpsKey(const QString &newWpsKey)
//{
//    wpsKey_ = newWpsKey;
//}




}

