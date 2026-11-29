#include "scriptfunx_agent_attach.h"
#include "ScriptDefines.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_agent_attach::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto child_agent_id_str  = sfx_extract_qstring(0);
    generic_type& errgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);
    if (dbgcode == 2) {
        std::cout<<"scriptfunx_agent_attach "<<"\n";
    }
    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_agent_attach" <<"\n";
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto ullok = false;
    iagnt::AgentIdType child_agent_id = child_agent_id_str.toULongLong(&ullok);
    if (!ullok)
    {
        // update error code
        double td = 21; // bad child agent id
        memcpy(errgt.data, &td, sizeof(td));
    }
    else
    {
        iagnt::Instagent::attach(agent->instagent_id(), child_agent_id);
    }

    // update error code
    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));

    return 0;

}
