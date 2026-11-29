#include "scriptfunx_var_get_number.h"
#include "ScriptDefines.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_var_get_number::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto varname  = sfx_extract_qstring(0);
    generic_type& gt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_var_get_number" << std::endl;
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
    double retval;
    bool bok = varpool->get_var_data<double>(varname, retval);
    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    return retval;
}
