#include "iagnt_rscheduler_pushtakeoffpath.h"
#include "InstagentWaypointPack.h"
#include "PointOfInterest.h"

iagnt_rscheduler_pushtakeoffpath::iagnt_rscheduler_pushtakeoffpath(QObject *parent)
    : iagnt::ResourceSchedulerBase(parent)
{
    loadConfigFromJson(this->native_plugin_name_);
}

iagnt_rscheduler_pushtakeoffpath::~iagnt_rscheduler_pushtakeoffpath()
{
}

iagnt::ResourceSchedulerBase *iagnt_rscheduler_pushtakeoffpath::create_plugin(QObject *parent)
{
    iagnt_rscheduler_pushtakeoffpath* t(new iagnt_rscheduler_pushtakeoffpath(parent));
    return t;
}

QString iagnt_rscheduler_pushtakeoffpath::take_resource(const QString &borrower_agentId, gaeacomm::COMM_RESOURCE_TYPE &rscType, int &err)
{
    QString result;
    // your code goes below
    //
    //

    rscType = this->rscheduler_resource_type();

    //
    // aircraft Now should have been located at a parking site
    //
    auto visitorInfo = agent()->get_visitor_agent_poi(borrower_agentId);
    auto poiKey = visitorInfo.first;
    auto agentLocation = visitorInfo.second;

    //
    QStringList wpspois_selected;
    const auto wpkkeys = agent()->wpkkeys_ordered();
    for (auto wpkkey : wpkkeys) {
        auto wpk = agent()->wpk_or_null(wpkkey);
        if (wpk
            && wpk->wpsGenPois().startsWith(poiKey) // check poi match current starting site
            && wpk->wpsUsage() == iagnt::wps_usage_rscwaypath // check map usage
            ) {
            wpspois_selected = wpk->wpsGenPois();
        }
    }

    if (wpspois_selected.isEmpty()) {
        // no resource found
        err = 1;
        return result;
    }


    // POI sequence has been taken
    if (!assigned_poikeyword_sequence_map_.contains(wpspois_selected)) {
        // update the assigned_poikey_map_
        assigned_poikeyword_sequence_map_.insert(wpspois_selected, borrower_agentId);
    } else {
        // the resource is already taken
        err = 2;
        return result;
    }

    // no errors
    err = 0;

    // update result
    result = "";

    //
    //
    // your code goes above
    iagnt::ResourceSchedulerBase::takeResourceBase(borrower_agentId);
    return result;
}

void iagnt_rscheduler_pushtakeoffpath::recycle_resource(const QString &borrower_agentId, int &err)
{

    // remove from the assigned_poikey_map_ if the agentId is in the map
    auto keys = assigned_poikeyword_sequence_map_.keys(borrower_agentId);
    for (auto key : keys) {
        assigned_poikeyword_sequence_map_.remove(key);
    }


    // your code goes above
    iagnt::ResourceSchedulerBase::recycleResourceBase(borrower_agentId);

}

void iagnt_rscheduler_pushtakeoffpath::initialize_resources(iagnt::Instagent *agent)
{
    if (!agent) {
        return;
    }
}

