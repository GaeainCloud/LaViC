#include "scriptfunx_poi_var_set_number.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"
#include "InstagentVariable.h"
#include "InstagentVariablePoolwrtPOI.h"

#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_poi_var_set_number::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    const auto poikwd  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    const auto varvalue = sfx_extract_number(2);
    generic_type& gt = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_poi_var_set_number" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    // 检查合理的poi
    auto poi = agent->poi_or_null_by_keyword(poikwd);
    if (!poi) {
        double td = 2;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }
    // 设定参数
    auto pool = poi->varpool();
    if (!pool) {
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    // 设定参数
    AgentVardefType vartype = pool->varType(varname);
    bool bok = false;
    switch(vartype)
    {
    case AGENT_VARDEF_NUMBER:
    {
        bok = pool->set_var_data<double>(varname, varvalue);
    }
    break;
    case AGENT_VARDEF_INTEGER:
    {
        int32_t ivalue = (int32_t)varvalue;
        bok = pool->set_var_data<int32_t>(varname, ivalue);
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
        double td = 3;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }
    poi->varpool()->init_decorator(varname);

#ifdef ENABLE_TRACE_LOG
    {
        std::stringstream ss;
        ss<<agent->instagent_id()<<" poikwd "<<poikwd.toStdString()<<" varname "<<varname.toStdString() <<" varvalue "<<varvalue;
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    return 0;

}
