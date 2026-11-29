#include "scriptfunx_get_agent_var_waypoints_stringreturn.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentAxnScript.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_waypoints_stringreturn::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto axnidstr = sfx_extract_qstring(1);
    const auto varname = sfx_extract_qstring(2);
    const auto mode = sfx_extract_integer(3); //每组多少个元素
    const auto count = sfx_extract_integer(4);//共多少组
    generic_type& errorgt   = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);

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

    QStringList rval;
    std::vector<NUMERICAL_TYPE> buffer;
    buffer.resize(mode*count);
    for(int i = 0; i < count; i++)
    {
        const WAYPOINT_TYPE_REF_EX& var = varstrs.at(i);
        for(int j  = 0; j < mode; j++)
        {
            buffer[i*mode+j] = var.waypoint.data[j];
            rval.push_back(std::move(QString::number(buffer[i*mode+j])));
        }
    }    
    result = rval.join(":").toStdString();

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_waypoints_stringreturn" <<" "<<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<mode<<" "<<count<<" "<<result<<"\n";
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
