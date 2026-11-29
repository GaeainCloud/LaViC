#include "scriptfunx_get_agent_longitude.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_longitude::operator ()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto dbgcode = sfx_extract_integer(1);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }


    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_agent_longitude" << std::endl;
    }

    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        return 0;
    }

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    agent->position(lon, lat, hgt, ref);

    return lon;
}
