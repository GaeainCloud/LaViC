#include "scriptfunx_set_agent_var_location.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_location::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 9) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto lon = sfx_extract_number(2);
    const auto lat = sfx_extract_number(3);
    const auto hgt = sfx_extract_number(4);
    const auto ref = sfx_extract_number(5);
    const auto simtimestamp = sfx_extract_number(6);
    generic_type& gt = parameters[7];
    const auto dbgcode = sfx_extract_integer(8);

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
    varpool->set_var_data_location(varname, lon,lat,hgt,ref,simtimestamp);

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_location" <<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue ["<<lon<<","<<lat<<","<<hgt<<","<<ref<<","<<simtimestamp<<"]\n";
    }
    return 0;

}
