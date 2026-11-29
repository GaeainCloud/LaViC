#include "scriptfunx_get_agent_lifespan.h"
#include "ScriptDefines.h"
#include "loghelper.h"
#include "Instagent.h"
#include "InstagentPool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_lifespan::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto dbgcode = sfx_extract_integer(1);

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
        return -1;
    }

    Instagent::E_LIFESPAN_STATUS lifestatus = agent->get_lifespan_status();

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_get_agent_lifespan "<<agentidstr.toStdString() <<" " <<lifestatus<< std::endl;
    }

    return (double)lifestatus;
}


