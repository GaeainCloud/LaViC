#include "scriptfunx_set_update_agent_formation_memberindex.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_update_agent_formation_memberindex::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto new_memberindex  = sfx_extract_integer(1);
    const auto dbgcode = sfx_extract_integer(2);

    uint64_t agentid = agentidstr.toULongLong();

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
    }
    double _isudapte = 0;
    if (agent)
    {
        auto agent_cur_memberindx = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
        if(agent_cur_memberindx == new_memberindex)
        {
            _isudapte = 1;
        }
        else
        {
            auto memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info(agentid);
            if(memberinfo.has_value())
            {
                iagnt::InstagentFormationsPool::tagFormationMemberInfo _memberinfo = std::move(memberinfo.value());
                _memberinfo.memberIndex = new_memberindex;
                if(iagnt::InstagentFormationsPool::instance().update_agent_formationmember_info(agentid,_memberinfo))
                {
                    _isudapte = 1;
                }
            }
        }
    }
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_update_agent_formation_memberindex" <<agentid<<" "<<_isudapte <<" new_memberindex "<<new_memberindex<<"\n";
    }
    return _isudapte;
}
