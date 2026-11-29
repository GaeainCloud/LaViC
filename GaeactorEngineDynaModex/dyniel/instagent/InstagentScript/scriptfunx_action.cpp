#include "scriptfunx_action.h"
#include "ScriptDefines.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_action::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    const auto axnkeyword = sfx_extract_qstring(0);

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(1);

    auto agent = sfx_get_agent;



    if (!agent) {
        return 0;
    }

    auto axn = agent->axn_or_null(axnkeyword);
    if (axn) {
        agent->do_action(axnkeyword);
    }
    if (dbgcode == 2) {
        std::cout << "Debugging Context: scriptfunx_action" <<axnkeyword.toStdString()<< std::endl;
    }

    return 0;

}
