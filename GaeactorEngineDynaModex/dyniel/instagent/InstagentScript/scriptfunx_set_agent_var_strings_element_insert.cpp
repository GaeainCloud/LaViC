#include "scriptfunx_set_agent_var_strings_element_insert.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_strings_element_insert::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto index = sfx_extract_integer(2);
    const auto stringval   = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }


    if (!agent)
    {
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    bool bvarstrs = agent->varpool()->set_var_data_stringlist_item_insert(varname,index,stringval);
    if(!bvarstrs)
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings_element_insert" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<index<<" "<<stringval.toStdString()<<" \n";
    }
    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
