#include "scriptfunx_get_target_modsig.h"
#include "ScriptDefines.h"
#include "IntelligenceBoard/IntelligenceBoard.h"
#include "IntelligenceBoard/IntelligenceItem.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_target_modsig::operator()(std::string& result,
                                                       parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    const auto tgtid = sfx_extract_qstring(0);

    def_sfx_extract_integer;
    const auto index = sfx_extract_integer(1);
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_target_modsig" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    auto ib = agent->intelligenceboard_or_null();
    if (!ib) {
        return 0;
    }

    const auto dfagntid = iagnt::InstagentCommon::id_qstring_to_uint64(tgtid);
    auto iitem = ib->get_iitem_by_dfagntid_or_nullptr(dfagntid);
    if (!iitem) {
        return 0;
    }
    const auto& refs = iitem->modsigs_ref();
    if (index >= 0 && index < refs.size()) {
        auto ref = refs.at(index);
        auto refstr = iagnt::InstagentCommon::uint64_to_id_qstring(std::move(ref)).toStdString();
        result.clear();
        for (std::size_t i = 0, n = refstr.size(); i < n; ++i)
        {
            result += refstr.at(i);
        }
    }

    return 0;

}
