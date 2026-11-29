#include "scriptfunx_is_target_known.h"
#include "ScriptDefines.h"
#include "IntelligenceBoard/IntelligenceBoard.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_is_target_known::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    const auto tgtid = sfx_extract_qstring(0);

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(1);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_is_target_known" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    auto ib = agent->intelligenceboard_or_null();
    if (!ib) {
        return 0;
    }

    const auto dfagntid = iagnt::InstagentCommon::id_qstring_to_uint64(tgtid);
    return ib->is_target_known_by_dfagntid(dfagntid) ? 1 : 0;

}
