#include "scriptfunx_get_agent_parent.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_parent::operator()(std::string& result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr  = sfx_extract_qstring(0);
    const auto mode  = sfx_extract_integer(1);
    const auto dbgcode = sfx_extract_integer(2);

    Instagent * agent = nullptr;
    result = "";

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (agent)
    {
        iagnt::Instagent * parent = nullptr;
        switch (mode) {
        case E_AGENT_GET_PARENT_MODE_CUR:
        {
            parent = agent->mounting_parent();
        }
            break;
        case E_AGENT_GET_PARENT_MODE_PREV:
        {
            parent = agent->prev_valid_mounting_parent();
        }
        break;
        default:
            break;
        }

        if( parent != nullptr)
        {
            result = QString::number(parent->instagent_id()).toStdString();
        }
    }


    if (dbgcode == 2) 
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_parent" <<agentidstr.toStdString()<<" "<<mode<<" "<<result <<"\n";
    }
    return !result.empty()  ? 1 : 0;
}
