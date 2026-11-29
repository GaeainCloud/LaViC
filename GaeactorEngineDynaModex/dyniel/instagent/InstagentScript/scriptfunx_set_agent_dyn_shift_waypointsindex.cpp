#include "scriptfunx_set_agent_dyn_shift_waypointsindex.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_dyn_shift_waypointsindex::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto waypointsindex   = sfx_extract_integer(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode      = sfx_extract_integer(3);

    Instagent * agent = nullptr;

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    if(waypointsindex < 0 && waypointsindex >= agent->wpkkeys_ordered_pattern().size())
    {
        double td = 2;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
//    agent->get_waypointsIndexActive();
    double td = (double)agent->shift_waypointsIndex_to_active(waypointsindex);

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_dyn_shift_waypointsindex" <<agentidstr.toStdString() <<" "
                  <<td<<" "
                  << waypointsindex<<" \n";
    }

    memcpy(errorgt.data, &td, sizeof(td));
    return td;
}
