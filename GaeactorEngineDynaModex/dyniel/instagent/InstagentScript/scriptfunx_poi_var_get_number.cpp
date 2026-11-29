#include "scriptfunx_poi_var_get_number.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"
#include "InstagentVariable.h"
#include "InstagentVariablePoolwrtPOI.h"
#include "loghelper.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_poi_var_get_number::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto poikwd  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);
    generic_type& gt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_poi_var_get_number" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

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

    double retval;
    AgentVardefType vartype = pool->varType(varname);
    bool bok = false;
    switch(vartype)
    {
    case AGENT_VARDEF_NUMBER:
    {
        bok = pool->get_var_data<double>(varname, retval);
    }
    break;
    case AGENT_VARDEF_INTEGER:
    {
        int32_t ivalue;
        bok = pool->get_var_data<int32_t>(varname, ivalue);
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
    pool->get_var_data(varname,retval);
    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    pool->init_decorator(varname);
#ifdef ENABLE_TRACE_LOG
    {
        std::stringstream ss;
        ss<<agent->instagent_id()<<" poikwd "<<poikwd.toStdString()<<" varname "<<varname.toStdString() <<" varvalue "<<var->data_d();
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif
    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    return retval;

}
