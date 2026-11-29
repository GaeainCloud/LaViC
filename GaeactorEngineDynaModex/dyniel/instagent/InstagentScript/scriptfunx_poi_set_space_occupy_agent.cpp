#include "scriptfunx_poi_set_space_occupy_agent.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_poi_set_space_occupy_agent::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4)
    {
        double td = 1;
        return td;
    }

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto poikwd   = sfx_extract_qstring(0);
    const auto agentidstr   = sfx_extract_qstring(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_poi_set_space_occupy_agent" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    auto poi = agent->poi_or_null_by_keyword(poikwd);
    if (!poi) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    auto keylist = poi->poiKey().split("_");
    iagnt::AgentIdType occupy_agent_id = agentidstr.toULongLong();
    if(keylist.size() == 2)
    {
        uint64_t poiid = keylist.at(1).toULongLong();
        agent->set_event_occupy_agent_id(poiid, occupy_agent_id);
    }

#ifdef ENABLE_TRACE_LOG
    {
        std::stringstream ss;
        ss<<agent->instagent_id()<<" poikey "<<poi->poiKey().toStdString()<<" poikwd "<<poikwd.toStdString()<<" occupy_agent "<<occupy_agent_id<<" "<<occupy_agent_id;
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return td;
}
