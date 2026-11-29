#include "scriptfunx_get_stopping_vicinity_dist.h"
#include "ScriptDefines.h"
#include "InstagentStopCondition.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_stopping_vicinity_dist::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 1) return 0;

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(0);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_stopping_vicinity_dist" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    return agent->stop_cond()->vicinity_distance();

}
