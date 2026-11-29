#include "scriptfunx_comm_upsert_contact.h"
#include "ScriptDefines.h"
#include "AgentContacts.h"
#include "GaeaComm.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_comm_upsert_contact::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto agentIdStr2  = sfx_extract_qstring(0);
    generic_type& errgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);
    if (dbgcode == 2) {
        std::cout<<"scriptfunx_comm_upsert_contact "<<std::endl;
    }
    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_comm_upsert_contact" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto& agntcnts = gaeacomm::AgentContacts::getInstance();
    auto agentIdStr = QString::number(agent->agentId());
    agntcnts.addContactMutually(agentIdStr, agentIdStr2);

    auto& comm = gaeacomm::GaeaComm::getInstance();
    auto connected = comm.isCommRoutingViable(agentIdStr, agentIdStr2);

    if (!connected) {
        double td = 4;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    // update error code
    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));

    return 0;

}
