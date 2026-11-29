#include "scriptfunx_get_agent_var_waypoints_length.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"
#include "InstagentAxnScript.h"

double iagnt::scriptfunx_get_agent_var_waypoints_length::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto axnidstr = sfx_extract_qstring(1);
    const auto varname = sfx_extract_qstring(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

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
    int32_t isize = 0;
    if(axnidstr.isEmpty())
    {
        isize = agent->varpool()->get_var_data_waypoints_size(varname);
    }
    else
    {
        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
        {
            isize = pInstagentAxnScript->get_var_data_waypoints_size(varname);
        }
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_waypoints_length" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<isize<< "\n";
    }

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return isize;

}
