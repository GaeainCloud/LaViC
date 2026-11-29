#include "scriptfunx_set_speed.h"
#include "ScriptDefines.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_speed::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_number;
    def_sfx_extract_integer;
    const auto speed   = sfx_extract_number(0);
    const auto dbgcode = sfx_extract_integer(1);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_speed" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    agent->set_speed(speed);

#ifdef ENABLE_TRACE_LOG
    {
        std::stringstream ss;
        ss<<agent->instagent_id()<<" update_speed-- set speed "<<speed;
        TRACE_LOG_PRINT_EX2(ss);
    }
#endif
    return 0;

}
