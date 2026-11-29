#include "scriptfunx_get_agent_var_d.h"
#include "ScriptDefines.h"
#include "InstagentVariablePool.h"
#include "InstagentVariable.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_var_d::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    const auto varname = sfx_extract_qstring(0);

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(1);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_agent_var_d" << std::endl;
    }

    if (!agent) {
        return 0;
    }
    auto varpool = agent->varpool();
    if (!varpool) {
        return 0;
    }
    double data;
    bool bok = varpool->get_var_data<double>(varname,data);
    //std::cout<<"get data:"<<varname.toStdString()<<" "<<data<<std::endl;
    return std::move(data);

}
