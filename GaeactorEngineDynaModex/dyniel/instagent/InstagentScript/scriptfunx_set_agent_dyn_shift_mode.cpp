#include "scriptfunx_set_agent_dyn_shift_mode.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"
#include "InstagentPool.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_dyn_shift_mode::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto tgtdynname   = sfx_extract_qstring(1);
    const auto tgtdynmode      = sfx_extract_integer(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode      = sfx_extract_integer(4);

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

    bool bret = tft_dyn->shift_mode(tgtdynmode);
    if (!bret)
    {
        // shift mode failed
        double td = 8;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_dyn_shift_mode" <<tgtdynname.toStdString() <<" "
                  << tgtdynmode<<" \n";
    }

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;
}
