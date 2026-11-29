#include "scriptfunx_get_agent_formation_memberindex.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_formation_memberindex::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    generic_type& statuscode   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    uint64_t agentid = agentidstr.toULongLong();

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
        agentid = agent->agentId();
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentid);
    }
    double status_code = 0;
    double _memberIndex = -1;
    if (agent)
    {
        auto formation_memberinfo = iagnt::InstagentFormationsPool::instance().get_agent_formationmember_info_memberIndex(agentid);
        if(formation_memberinfo.has_value())
        {
            _memberIndex = formation_memberinfo.value();
            status_code=1;
        }
    }
    memcpy(statuscode.data, &status_code, sizeof(status_code));
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_formation_memberindex" << agentid <<" "<<status_code<<" "<<_memberIndex <<"\n";
    }
    return _memberIndex;
}
