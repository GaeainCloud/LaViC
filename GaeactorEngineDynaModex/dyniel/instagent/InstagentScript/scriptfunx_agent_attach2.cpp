#include "scriptfunx_agent_attach2.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_agent_attach2::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto parent_agent_id_str  = sfx_extract_qstring(0);
    generic_type& errgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;


    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto child_agent_id = agent->agentId();
    auto ullok = false;
    iagnt::AgentIdType parent_agent_id = parent_agent_id_str.toULongLong(&ullok);
    if (!ullok)
    {
        // update error code
        double td = 21; // bad child agent id
        memcpy(errgt.data, &td, sizeof(td));
    }
    else
    {
        auto parent_agent = iagnt::InstagentPool::instance()->instagnt_or_null(parent_agent_id);
        if (!parent_agent)
        {
            // update error code
            double td = 23; // bad child agent id
            memcpy(errgt.data, &td, sizeof(td));
            return td;
        }
        iagnt::Instagent::attach(parent_agent_id,child_agent_id);
    }
    if (dbgcode == 2)
    {
        std::cout<<"scriptfunx_agent_attach2 "<<parent_agent_id<<" attach "<<child_agent_id<<"\n";
    }

    // update error code
    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));

    return 0;


}
