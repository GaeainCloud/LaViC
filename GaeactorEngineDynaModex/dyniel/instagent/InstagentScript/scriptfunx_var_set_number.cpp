#include "scriptfunx_var_set_number.h"
#include "ScriptDefines.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_var_set_number::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto varname = sfx_extract_qstring(0);
    const auto varvalue = sfx_extract_number(1);
    generic_type& gt    = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_var_set_number" << std::endl;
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
    bool bok = varpool->set_var_data<double>(varname, varvalue);

    if (!bok) {
        double td = 4;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    // update error code
    double td = 0;
    memcpy(gt.data, &td, sizeof(td));

    return 0;

}
