#include "scriptfunx_agent_detach2.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "InstagentWaypointPack.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_agent_detach2::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    //    const auto parent_agent_id_str  = sfx_extract_qstring(0);
    const auto child_dyn_keyword = sfx_extract_qstring(0);
    const auto child_wpk_keyword  = sfx_extract_qstring(1);
    generic_type& errgt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_agent_detach2" <<"\n";
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto parent_agent = agent->mounting_parent();
    //        auto parent_agent = iagnt::InstagentPool::instance()->instagnt_or_null(parent_agent_id);
    if (!parent_agent) {
        // update error code
        double td = 23; // bad child agent id
        memcpy(errgt.data, &td, sizeof(td));
//        std::cout << QString("PANIC!@scriptfunx_agent_detach2 w. %1").arg(td).toStdString()<<"\n";
        return td;
    } else {
        auto wpk = agent->wpk_by_keyword_or_null(child_wpk_keyword);
        if (!wpk) {
            // update error code
            double td = 22; // bad child agent wpk
            memcpy(errgt.data, &td, sizeof(td));
            //std::cout << QString("PANIC!@scriptfunx_agent_detach2 w. %1").arg(td).toStdString()<<"\n";
            return td;
        }
        auto dyn = agent->dynamics_or_null(child_dyn_keyword);
        if (!dyn) {
            // update error code
            double td = 20; // bad dynamics preparation
            memcpy(errgt.data, &td, sizeof(td));
//            std::cout << QString("PANIC!@scriptfunx_agent_detach2 w. %1").arg(td).toStdString()<<"\n";
            return td;
        }
        auto child_agent_id = agent->agentId();
        iagnt::Instagent::detach(parent_agent->instagent_id(),child_agent_id, child_dyn_keyword, child_wpk_keyword);
        std::cout << "detach2 detaching"
                  << child_agent_id << " "
                  << child_dyn_keyword.toStdString() << " "
                  << child_wpk_keyword.toStdString() <<"\n";
        // update error code
        double td = 0;
        memcpy(errgt.data, &td, sizeof(td));

        return 0;
    }

}
