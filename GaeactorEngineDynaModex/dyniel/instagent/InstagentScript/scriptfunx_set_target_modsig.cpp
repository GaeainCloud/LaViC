#include "scriptfunx_set_target_modsig.h"
#include "ScriptDefines.h"
#include "IntelligenceBoard/IntelligenceBoard.h"
#include "IntelligenceBoard/IntelligenceItem.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_set_target_modsig::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    const auto tgtid = sfx_extract_qstring(0);
    const auto modsig = sfx_extract_qstring(1);

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_target_modsig" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    auto ib = agent->intelligenceboard_or_null();
    if (!ib) {
        return 0;
    }

    const auto dfagntid = iagnt::InstagentCommon::id_qstring_to_uint64(tgtid);
    const auto modsigid = iagnt::InstagentCommon::id_qstring_to_uint64(modsig);
    ib->set_target_dfagntid_and_modsig(dfagntid, modsigid);

    return 0;

}
