#include "scriptfunx_set_target_agent_speed.h"
#include "ScriptDefines.h"
#include "loghelper.h"
#include "InstagentPool.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_set_target_agent_speed::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_number;
    def_sfx_extract_integer;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto speed   = sfx_extract_number(1);
    const auto dbgcode = sfx_extract_integer(2);

    Instagent * agent = nullptr;

    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (!agent) {
        return 0;
    }
    agent->set_speed(speed);
    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_target_agent_speed" <<agentidstr.toStdString() <<" "
                  <<speed<<" \n";
    }
    return 0;

}


