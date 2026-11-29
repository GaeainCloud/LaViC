#include "scriptfunx_agent_detach.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "InstagentWaypointPack.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_agent_detach::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto child_agent_id_str  = sfx_extract_qstring(0);
    const auto child_dyn_keyword = sfx_extract_qstring(1);
    const auto child_wpk_keyword  = sfx_extract_qstring(2);
    generic_type& errgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_agent_detach" <<"\n";
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto ullok = false;
    iagnt::AgentIdType child_agent_id = child_agent_id_str.toULongLong(&ullok);

    if (!ullok) {
        // update error code
        double td = 21; // bad child agent id
        memcpy(errgt.data, &td, sizeof(td));
        return td;
    } else {
        auto child_agent = iagnt::InstagentPool::instance()->instagnt_or_null(child_agent_id);
        if (!child_agent) {
            // update error code
            double td = 21; // bad child agent id
            memcpy(errgt.data, &td, sizeof(td));
            return td;
        } else {
            auto wpk = child_agent->wpk_by_keyword_or_null(child_wpk_keyword);
            if (!wpk) {
                // update error code
                double td = 22; // bad child agent wpk
                memcpy(errgt.data, &td, sizeof(td));
                return td;
            }
            auto dyn = child_agent->dynamics_or_null(child_dyn_keyword);
            if (!dyn) {
                // update error code
                double td = 20; // bad dynamics preparation
                memcpy(errgt.data, &td, sizeof(td));
                return td;
            }
            iagnt::Instagent::detach(agent->instagent_id(), child_agent_id, child_dyn_keyword, child_wpk_keyword);
            // update error code
            double td = 0;
            memcpy(errgt.data, &td, sizeof(td));

            return 0;
        }
    }
}
