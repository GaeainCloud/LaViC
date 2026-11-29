#include "scriptfunx_is_formation_contains_agent.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_is_formation_contains_agent::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationCode  = sfx_extract_qstring(0);
    const auto agentidstr  = sfx_extract_qstring(1);
    const auto dbgcode = sfx_extract_integer(2);

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_is_formation_contains_agent" << std::endl;
    }

    uint64_t agentid = agentidstr.toULongLong();
    double _iscontain = -1;
    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
    }

    if (agent)
    {
        std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
        if(formationSig_opt.has_value())
        {
            QString formationSig = formationSig_opt.value();

            bool iscontais = iagnt::InstagentFormationsPool::instance().is_formation_contains_agent(formationSig, agentid);
            _iscontain = iscontais?1:0;
        }
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_is_formation_contains_agent" <<formationCode.toStdString()<<" "<<agentid<<" "<<_iscontain <<"\n";
    }

    return _iscontain;
}
