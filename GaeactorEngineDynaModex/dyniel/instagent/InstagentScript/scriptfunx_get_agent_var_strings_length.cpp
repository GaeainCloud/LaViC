#include "scriptfunx_get_agent_var_strings_length.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_strings_length::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& errorgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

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
        return td;
    }

    int32_t isize = agent->varpool()->get_var_data_stringlist_size(varname);

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_strings_length" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<isize<< "\n";
    }

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return isize;

}
