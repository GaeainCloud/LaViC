#include "scriptfunx_exit_navigation.h"
#include "ScriptDefines.h"
#include "Instagent.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_exit_navigation::operator()(parameter_list_t parameters)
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
        std::cout << "Debugging Context: scriptfunx_exit_navigation" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    auto missionable_dynkeyword =
        agent->dynkeyword_of_category(iagnt::DynamicsCategoryMissionable);
    if (missionable_dynkeyword.isEmpty()) {
        return 0;
    }
    agent->shift_dynamics(missionable_dynkeyword);
    return 0;

}
