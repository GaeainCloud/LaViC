#include "scriptfunx_agent_detach2_to_location.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "InstagentWaypointPack.h"
#include "../StateEvaluatorSpace.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_agent_detach2_to_location::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_vector;
//    const auto parent_agent_id_str  = sfx_extract_qstring(0);
    const auto child_dyn_keyword = sfx_extract_qstring(0);
    const auto child_wpk_keyword  = sfx_extract_qstring(1);
    const auto dvalues     = parameters[2];
    generic_type& errgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);
    auto agent = sfx_get_agent;


    if (!agent)
    {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto parent_agent = agent->mounting_parent();
    //        auto parent_agent = iagnt::InstagentPool::instance()->instagnt_or_null(parent_agent_id);
    if (!parent_agent)
    {
        // update error code
        double td = 23; // bad child agent id
        memcpy(errgt.data, &td, sizeof(td));
//        std::cout << QString("PANIC!@scriptfunx_agent_detach2_to_location w. %1").arg(td).toStdString()<<"\n";
        return td;
    }
    else
    {
        if(!child_wpk_keyword.isEmpty())
        {
            auto wpk = agent->wpk_by_keyword_or_null(child_wpk_keyword);
            if (nullptr == wpk)
            {
                // update error code
                double td = 22; // bad child agent wpk
                memcpy(errgt.data, &td, sizeof(td));
                //std::cout << QString("PANIC!@scriptfunx_agent_detach2_to_location w. %1").arg(td).toStdString()<<"\n";
                return td;
            }
        }
        auto dyn = agent->dynamics_or_null(child_dyn_keyword);
        if (nullptr == dyn)
        {
            // update error code
            double td = 20; // bad dynamics preparation
            memcpy(errgt.data, &td, sizeof(td));
//            std::cout << QString("PANIC!@scriptfunx_agent_detach2_to_location w. %1").arg(td).toStdString()<<"\n";
            return td;
        }
        auto child_agent_id = agent->agentId();
        bool ok = false;
        tagSpaceLocation plocation;
        auto param_values = sfx_extract_vector(2, ok);
        if (ok && param_values.size() == sizeof(plocation.data)/sizeof(double))
        {
            memcpy(plocation.data, dvalues.data, sizeof(plocation.data));
            iagnt::Instagent::detach_to_location(parent_agent->instagent_id(),child_agent_id, child_dyn_keyword, child_wpk_keyword, &plocation);
        }

        if (dbgcode == 2)
        {
            std::cout << "scriptfunx_agent_detach2_to_location "
                      <<parent_agent->instagent_id()<<" "
                      << child_agent_id << " "
                      << child_dyn_keyword.toStdString() << " "
                      << child_wpk_keyword.toStdString() <<" "
                      <<plocation.data[0]<<" "
                      <<plocation.data[1]<<" "
                      <<plocation.data[2]<<" "
                      <<plocation.data[3]<<" "
                      <<plocation.data[4]<<"\n";
        }

        // update error code
        double td = 0;
        memcpy(errgt.data, &td, sizeof(td));

        return 0;
    }

}
