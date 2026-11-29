#include "scriptfunx_set_agent_remove_from_formation.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_remove_from_formation::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationCode  = sfx_extract_qstring(0);
    const auto agentidstr  = sfx_extract_qstring(1);
    const auto dbgcode = sfx_extract_integer(2);


    uint64_t agentid = agentidstr.toULongLong();
    double _isremove = -1;
    Instagent * agent = nullptr;
    auto deal=[&]()->int32_t{
        if (agent)
        {
            std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
            if(formationSig_opt.has_value())
            {
                QString formationSig = formationSig_opt.value();
                iagnt::InstagentFormationsPool::instance().remove_agent_from_formation_to_cycle(agentid, formationSig);
                return 1;
            }
        }
        return 0;
    };

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
        _isremove = deal();
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
        _isremove = deal();
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_remove_from_formation" <<_isremove <<"\n";
    }
    return _isremove;
}
