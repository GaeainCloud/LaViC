#include "scriptfunx_set_target_handling_agent_ids.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "redismanager.h"
#include "GaeaComm.h"
#include "AosKernelCommon.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_target_handling_agent_ids::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto targethandingid = sfx_extract_qstring(0);
    const auto followagentId = sfx_extract_qstring(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    std::vector<quint64> handling_agent_ids;
    quint64 followagentId_str = followagentId.toULongLong();
    handling_agent_ids.push_back(followagentId.toULongLong());
    std::vector<gaeacomm::LocationInformationBase> handling_agent_locations;
    gaeacomm::LocationInformationBase agentlocation;

    auto agent = iagnt::InstagentPool::instance()->instagnt_or_null(followagentId_str);
    if(agent)
    {
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;

        double roll = 0.0;
        double pitch = 0.0;
        double azimuth = 0.0;
        int ref = 0;
        agent->position(lon, lat, hgt, ref);
        agent->attitude(roll, pitch, azimuth);
        agentlocation = gaeacomm::LocationInformationBase{lon, lat, hgt, ref, gaeacomm::GaeaComm::getInstance().conn_channel().get_simparams().sim_timestamp, roll, pitch, azimuth, true};
    }
    handling_agent_locations.push_back(std::move(agentlocation));
#ifdef USING_TRANS_BY_ECAL
    int tgtfsn_id_size = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
    QString targethandingid_val = targethandingid.mid(tgtfsn_id_size, targethandingid.size() - tgtfsn_id_size);
    auto targethandinglist = targethandingid_val.split("_");
    if(targethandinglist.size() == 2)
    {
        gaeacomm::GaeaComm::getInstance().conn_channel().publish_updateTargetHandingFollowAgentList(targethandinglist.at(0).toULongLong(), targethandinglist.at(1).toULongLong(), handling_agent_ids, handling_agent_locations, false, false);
    }
#else

    if(!gaeacomm::ConnectionGraph::update_handing_agents(targethandingid, handling_agent_ids, false))
    {
        // err return
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return -1;
    }
#endif
    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
