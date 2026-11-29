#include "scriptfunx_get_agent_var_strings.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_strings::operator()(std::string& result,parameter_list_t parameters)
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
    result = "";
    QStringList varstrs;
    bool bvarstrs = agent->varpool()->get_var_data(varname,varstrs);
    if(bvarstrs)
    {
        result = varstrs.join(":").toStdString();
    }
    else
    {
        double td = -2;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_strings" <<agentidstr.toStdString()<<" "<<varname.toStdString()<<" "<<" "<<result<< "\n";
    }
    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
