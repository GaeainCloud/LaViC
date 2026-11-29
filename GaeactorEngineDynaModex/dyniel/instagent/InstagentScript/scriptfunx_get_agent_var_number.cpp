#include "scriptfunx_get_agent_var_number.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_number::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& gt   = parameters[2];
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
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    auto varpool = agent->varpool();
    if (!varpool) {
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }
    double retval;
    AgentVardefType vartype = varpool->varType(varname);
    bool bok = false;
    switch(vartype)
    {
    case AGENT_VARDEF_NUMBER:
    {
        bok = varpool->get_var_data<double>(varname, retval);
    }
    break;
    case AGENT_VARDEF_INTEGER:
    {
        int32_t ivalue;
        bok = varpool->get_var_data<int32_t>(varname, ivalue);
        retval = ivalue;
    }
    break;
    default:
    {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }
    break;
    }
    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_number " <<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<retval<<"\n";
    }
    return retval;
}
