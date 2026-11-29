#include "scriptfunx_get_agent_var_string.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_string::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& gt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_string" << std::endl;
    }

    Instagent * agent = nullptr;
    result = "";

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
        return -1;
    }

    auto varpool = agent->varpool();
    if (!varpool) {
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return -1;
    }

    QString retval;
    // 设定参数
    bool bok = varpool->get_var_data_string(varname,retval);
    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return -1;
    }

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    result = retval.toStdString();

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_string" <<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue "<<result<<"\n";
    }
    return result.empty() ? 1 : 0;
}
