#include "scriptfunx_set_agent_var_strings.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_strings::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto agentidstr = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto strings = sfx_extract_qstring(2);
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

    QStringList varstrs = strings.split(":");

    bool bvarstrs = agent->varpool()->set_var_data(varname,varstrs);
    if(!bvarstrs)
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_strings" <<" "<<agentidstr.toStdString()<<" "<<varname.toStdString()<<" ";
        for(int i = 0; i < varstrs.size(); i++)
        {
            std::cout<<varstrs.at(i).toStdString()<<" ";
        }
        std::cout<<" \n";
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
