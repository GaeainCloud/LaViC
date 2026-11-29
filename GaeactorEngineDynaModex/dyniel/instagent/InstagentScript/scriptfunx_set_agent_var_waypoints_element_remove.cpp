#include "scriptfunx_set_agent_var_waypoints_element_remove.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_waypoints_element_remove::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto index = sfx_extract_integer(2);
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


    if (!agent)
    {
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }


    bool bvarstrs = agent->varpool()->set_var_data_waypoints_item_remove(varname,index);
    if(!bvarstrs)
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_waypoints_element_remove" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<index<<" \n";
    }
    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
