#include "scriptfunx_set_agent_var_string.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_string::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto varvalue = sfx_extract_qstring(2);
    generic_type& gt = parameters[3];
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

    // 设定参数

    // 设定参数
    bool bok = varpool->set_var_data<QString>(varname, varvalue);

    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    if (dbgcode == 2) {
        std::cout<<"scriptfunx_set_agent_var_string :"<<agentidstr.toStdString()<<" varname "<<varname.toStdString()<<" varvalue "<<varvalue.toStdString()<<"\n";
    }

    double td = 0;
    memcpy(gt.data, &td, sizeof(td));
    return 0;

}
