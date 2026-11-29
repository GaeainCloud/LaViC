#include "scriptfunx_set_agent_var_d.h"
#include "ScriptDefines.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_var_d::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    const auto varname = sfx_extract_qstring(0);

    def_sfx_extract_number;
    const auto value = sfx_extract_number(1);

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_agent_var_d" << std::endl;
    }

    if (!agent) {
        return 0;
    }
    auto varpool = agent->varpool();
    if (!varpool) {
        return 0;
    }
    varpool->set_var_data<double>(varname, value);

    return 0;

}
