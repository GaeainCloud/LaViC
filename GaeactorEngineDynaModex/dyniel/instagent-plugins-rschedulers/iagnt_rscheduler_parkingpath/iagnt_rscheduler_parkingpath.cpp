#include "iagnt_rscheduler_parkingpath.h"
#include "InstagentWaypointPack.h"
#include "PointOfInterest.h"

iagnt_rscheduler_parkingpath::iagnt_rscheduler_parkingpath(QObject *parent)
    : iagnt::ResourceSchedulerBase(parent)
{
    loadConfigFromJson(this->native_plugin_name_);
}

iagnt_rscheduler_parkingpath::~iagnt_rscheduler_parkingpath()
{
}

iagnt::ResourceSchedulerBase *iagnt_rscheduler_parkingpath::create_plugin(QObject *parent)
{
    iagnt_rscheduler_parkingpath* t(new iagnt_rscheduler_parkingpath(parent));
    return t;
}

QString iagnt_rscheduler_parkingpath::take_resource(const QString &borrower_agentId,
                                                    gaeacomm::COMM_RESOURCE_TYPE &rscType,
                                                    int &err)
{
    QString result;
    // your code goes below
    //
    //

    rscType = this->rscheduler_resource_type();

    auto visitorInfo = agent()->get_visitor_agent_poi(borrower_agentId);
    auto poiKey = visitorInfo.first;
    auto agentLocation = visitorInfo.second;

    // update result
    result = "";
    QString poikeyword_result = "";

    QRegularExpression re("P(\\d+)");

    auto pkid_result = std::numeric_limits<int>::max();
    const auto wpkkeys = agent()->wpkkeys_ordered();
    for (auto wpkkey : wpkkeys) {
        auto wpk = agent()->wpk_or_null(wpkkey);
        if (wpk
            && wpk->wpsGenPois().startsWith(poiKey) // check poi
            && wpk->wpsUsage() == iagnt::wps_usage_rscwaypath // check map usage
            ) {
                // starting from current poiKey and check the last poiKey in the waypoint pack
                // the last poiKey is the destination poiKey, i.e. the parking poiKey
            auto pkpoikey = wpk->wpsGenPois().last();
            auto poi = agent()->poi_or_null(pkpoikey);
            if (poi) {
                // extract the parking poi keyword match the format "P1001"
                auto poikeyword = poi->poiKeyword();
                // NOTE that the keyword is in the format like "P1001"
                // extract the integer in the keyword using QRegularExpression
                // the expression should match the format "P1001" a P followed by a number

                auto match = re.match(poikeyword);
                if (match.hasMatch() 
                    && 
                    !assigned_poikeyword_map_.contains(poikeyword)) {
                    auto pkid = match.captured(1).toInt();
                    if (pkid > 0 && pkid < pkid_result) {
                        // take the resource with the smallest pkid
                        pkid_result = pkid;
                        // update result
                        result = wpkkey;
                        poikeyword_result = poikeyword;
                    }
                }
            }
        }
    }

    if (result.isEmpty()) {
        // no resource found
        err = 1;
        return result;
    }


    if (!assigned_poikeyword_map_.contains(poikeyword_result)) {
        // update the assigned_poikey_map_
        assigned_poikeyword_map_.insert(poikeyword_result, borrower_agentId);
    } else {
        // the resource is already taken
        err = 2;
        return result;
    }

    err = 0;

    //
    // your code goes above
    // the resource assignment finished and record the agentId that accept the resource
    iagnt::ResourceSchedulerBase::takeResourceBase(borrower_agentId);
    return result;
}

void iagnt_rscheduler_parkingpath::recycle_resource(const QString &borrower_agentId, int &err)
{
    
    // remove from the assigned_poikey_map_ if the agentId is in the map
    auto keys = assigned_poikeyword_map_.keys(borrower_agentId);
    for (auto key : keys) {
        assigned_poikeyword_map_.remove(key);
    }
    
    // your code goes above
    iagnt::ResourceSchedulerBase::recycleResourceBase(borrower_agentId);
}

void iagnt_rscheduler_parkingpath::initialize_resources(iagnt::Instagent *agent)
{
    if (!agent) {
        return;
    }


    // build a sql data to facilitate the data search logics
}

