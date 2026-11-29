#include "scriptfunx_get_agent_waypointsindex.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_waypointsindex::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto type   = sfx_extract_qstring(1);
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
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    double ret = 0;
    double td = -2;
    if(type == "size")
    {
        ret = agent->wpkkeys_ordered_pattern().size();
        td = 0;
    }
    else if(type == "curindex")
    {
        ret = agent->get_waypointsIndexActive();
        td = 0;
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_waypointsindex" <<agentidstr.toStdString() <<" "
                  <<td<<" \n";
    }

    memcpy(errorgt.data, &td, sizeof(td));
    return ret;
}
