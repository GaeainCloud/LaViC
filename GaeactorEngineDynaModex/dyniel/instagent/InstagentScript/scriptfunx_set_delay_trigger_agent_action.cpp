#include "scriptfunx_set_delay_trigger_agent_action.h"
#include "ScriptDefines.h"
#include "loghelper.h"
#include "Instagent.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_delay_trigger_agent_action::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto actionname   = sfx_extract_qstring(1);
    const auto delay_time_ms   = sfx_extract_integer(2);
    const auto dbgcode = sfx_extract_integer(3);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_set_delay_trigger_agent_action" << std::endl;
    }

    if (!agent) {
        return 0;
    }

    agent->set_delay_trigger_action(actionname,delay_time_ms);

    if (dbgcode == 2) {
        std::cout << "Debugging Context: scriptfunx_set_delay_trigger_agent_action " <<agent->instagent_id()<<" "<<actionname.toStdString() <<" "<<delay_time_ms<< std::endl;
    }

    return 0;

}
