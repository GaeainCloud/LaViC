#include "scriptfunx_navigate.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"

#include "InstagentPool.h"
#include "InstagentVariablePool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_navigate::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 7) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto tgtlon = sfx_extract_number(1);
    const auto tgtlat = sfx_extract_number(2);
    const auto tgthgt = sfx_extract_number(3);

    def_sfx_extract_integer;
    const auto tgtref = sfx_extract_integer(4);
    const auto tgtsimtimestamp = sfx_extract_number(5);
    const auto dbgcode = sfx_extract_integer(6);

    Instagent * agent = nullptr;

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    auto dynamics = agent->current_dynamics_or_null();
    if (!dynamics) {
        return 0;
    }

    int rt = static_cast<int>(dynamics->navigate(agent->runtime_delta_t(),
                                                 tgtlon,
                                                 tgtlat,
                                                 tgthgt,
                                                 tgtref,
                                                 tgtsimtimestamp));
    if (dbgcode ==2) {
        std::cout << "Debugging Context: scriptfunx_navigate"
                  <<agent->runtime_delta_t()<<" "
             <<tgtlon<<" "
             <<tgtlat<<" "
             <<tgthgt<<" "
             <<tgtref<<" "
             <<tgtsimtimestamp<< "\n";
    }

    return rt;

}
