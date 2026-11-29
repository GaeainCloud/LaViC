#include "scriptfunx_get_agent_var_waypoints.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentAxnScript.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_waypoints::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 8) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_vector;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto axnidstr = sfx_extract_qstring(1);
    const auto varname = sfx_extract_qstring(2);
    const auto mode = sfx_extract_integer(3); //每组多少个元素
    const auto count = sfx_extract_integer(4);//共多少组
    bool bok = false;
    const auto waypoint_buffer = sfx_extract_vector(5,bok);
    generic_type& retwaypoints   = parameters[5];
    generic_type& errorgt   = parameters[6];
    const auto dbgcode = sfx_extract_integer(7);


    if(!bok || (waypoint_buffer.size() % mode) != 0 || (waypoint_buffer.size() / mode) != count )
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


    if (!agent) {
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }


    QList<WAYPOINT_TYPE_REF_EX> varstrs;

    bool bvarstrs = false;
    if(axnidstr.isEmpty())
    {
        bvarstrs = agent->varpool()->get_var_data(varname,varstrs);
    }
    else
    {
        iagnt::InstagentAxnScript *pInstagentAxnScript = agent->axn_or_null(axnidstr.toULongLong());
        if(pInstagentAxnScript && pInstagentAxnScript->axnActivated())
        {
            bvarstrs = pInstagentAxnScript->get_var_data(varname,varstrs);
        }
    }
    if(!bvarstrs)
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    std::vector<NUMERICAL_TYPE> buffer;
    buffer.resize(waypoint_buffer.size());
    for(int i = 0; i < count; i++)
    {
        const WAYPOINT_TYPE_REF_EX& var = varstrs.at(i);
        for(int j  = 0; j < mode; j++)
        {
            buffer[i*mode+j] = var.waypoint.data[j];
        }
    }

    memcpy(retwaypoints.data, buffer.data(), waypoint_buffer.size() * sizeof(double));


    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_waypoints" <<" "<<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<mode<<" "<<count<<" ";
        for(int i = 0; i < count; i++)
        {
            const WAYPOINT_TYPE_REF_EX& var = varstrs.at(i);
            for(int j  = 0; j < mode; j++)
            {
                std::cout<<var.waypoint.data[j]<<" ";
            }
        }
        std::cout<<" \n";
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
