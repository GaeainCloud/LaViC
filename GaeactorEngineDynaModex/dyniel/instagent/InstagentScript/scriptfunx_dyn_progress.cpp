#include "scriptfunx_dyn_progress.h"
#include "ScriptDefines.h"

#include "Instagent.h"
#include "InstagentPool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_dyn_progress::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;


    const auto agentidstr = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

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
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings_by_handling_agent_ids" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    double curdist = agent->current_total_distance();
    double sumdist = agent->summary_total_distance();

    if (sumdist > 1E-5) {
        return curdist / sumdist * 100.0;
    } else {
        return 0.0;
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
