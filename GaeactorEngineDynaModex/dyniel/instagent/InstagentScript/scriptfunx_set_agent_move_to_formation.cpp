#include "scriptfunx_set_agent_move_to_formation.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_move_to_formation::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 4) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationCode  = sfx_extract_qstring(0);
    const auto agentidstr  = sfx_extract_qstring(1);    
    const auto enableautocreatefromation = sfx_extract_integer(2);
    const auto dbgcode = sfx_extract_integer(3);

    uint64_t agentid = agentidstr.toULongLong();

    Instagent * agent = nullptr;
    auto deal=[&]()->int32_t{

        return 0;
    };

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
    }
    double movetype = -1;
    if (agent)
    {
        std::optional<QString> formationSig_opt = iagnt::InstagentFormationsPool::instance().get_formation_sig_by_code(formationCode);
        if(formationSig_opt.has_value())
        {
            QString formationSig = formationSig_opt.value();

            InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE move_ret = iagnt::InstagentFormationsPool::instance().move_agent_to_formation(agentid, formationSig, (enableautocreatefromation == 1) ? true:false);
            movetype = move_ret;
        }
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_agent_move_to_formation" <<formationCode.toStdString() <<" "
                  <<formationCode.toStdString() <<" "
                  <<agentid <<" "
                  <<enableautocreatefromation<<" "
                  <<movetype <<"\n";
    }
    return movetype;
}
