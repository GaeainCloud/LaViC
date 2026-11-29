#include "scriptfunx_get_agent_dyn_shift_mode.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"
#include "InstagentPool.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_dyn_shift_mode::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto tgtdynname   = sfx_extract_qstring(1);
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

    auto tft_dyn = agent->dynamics_or_null(tgtdynname);
    if (nullptr == tft_dyn)
    {
        // bad dynamics shift
        double td = 9;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    int bret = tft_dyn->get_current_mode();
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_dyn_shift_mode" <<tgtdynname.toStdString() <<" "
                  << bret<<" \n";
    }

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return bret;
}
