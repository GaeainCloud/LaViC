#include "scriptfunx_set_agent_var_location_ex.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"
#include "loghelper.h"
#include "StateEvaluatorSpace.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_location_ex::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    bool bok;
    const auto location = sfx_extract_vector(2,bok);
    generic_type& gt = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);
    if(!bok || location.size() != LOCATION_ELEMENT_SIZE)
    {
        double td = -1;
        memcpy(gt.data, &td, sizeof(td));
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
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return td;
    }

    auto varpool = agent->varpool();
    if (!varpool) {
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return td;
    }
    // 设定参数
    varpool->set_var_data_location(varname, location[0], location[1], location[2], location[3], location[4]);

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_location" <<agent->instagent_id()<<" varname "<<varname.toStdString() <<" varvalue ["<<location[0]<<","<<location[1]<<","<<location[2]<<","<<location[3]<<","<<location[4]<<"]\n";
    }
    return 0;

}
