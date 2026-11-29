#include "scriptfunx_get_agent_var_waypoints_element.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentAxnScript.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_waypoints_element::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;    
    def_sfx_extract_vector;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto axnidstr = sfx_extract_qstring(1);
    const auto varname = sfx_extract_qstring(2);
    const auto index = sfx_extract_integer(3);
    generic_type& retwaypoint   = parameters[4];
    generic_type& errorgt   = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);


    bool bok = false;
    const auto waypoint_buffer = sfx_extract_vector(2,bok);

    if(!bok || waypoint_buffer.size() <= 0 || waypoint_buffer.size() > WAYPOINT_ELEMENT_SIZE)
    {
        double td = -3;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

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

    WAYPOINT_TYPE_REF_EX varstrs;
    bool bvarstrs = false;
    if(axnidstr.isEmpty())
    {
        bvarstrs = agent->varpool()->get_var_data_waypoints_item(varname,index,varstrs);
    }
    else
    {
        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
        {
            bvarstrs = pInstagentAxnScript->get_var_data_waypoints_item(varname,index,varstrs);
        }
    }
    if(bvarstrs)
    {
        memcpy(retwaypoint.data, varstrs.waypoint.data, waypoint_buffer.size() * sizeof(double));
    }
    else
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_waypoints_element" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<index<<" ";
        for(int j = 0; j < waypoint_buffer.size(); j++)
        {
            std::cout<<varstrs.waypoint.data[j]<<" ";
        }
        std::cout<<" \n";
    }
    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
