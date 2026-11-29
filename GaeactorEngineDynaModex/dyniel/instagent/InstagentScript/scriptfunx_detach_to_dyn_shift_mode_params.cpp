#include "scriptfunx_detach_to_dyn_shift_mode_params.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"
#include "InstagentWaypointPack.h"
#include "../StateEvaluatorSpace.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_detach_to_dyn_shift_mode_params::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_vector;
//    const auto parent_agent_id_str  = sfx_extract_qstring(0);
    const auto child_dyn_keyword = sfx_extract_qstring(0);
    const auto mode  = sfx_extract_integer(1);
    const auto dvalues     = parameters[2];    
    const auto immediately  = sfx_extract_integer(3);
    const auto bshift_dyn  = sfx_extract_integer(4);
    generic_type& errgt   = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);
    auto agent = sfx_get_agent;


    if(immediately != E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER && immediately != E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY)
    {
        double td = -3;
        memcpy(errgt.data, &td, sizeof(td));
        return td;
    }

    if (!agent)
    {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }


    auto dyn = agent->dynamics_or_null(child_dyn_keyword);
    if (nullptr == dyn)
    {
        // update error code
        double td = 20; // bad dynamics preparation
        memcpy(errgt.data, &td, sizeof(td));
//        std::cout << QString("PANIC!@scriptfunx_detach_to_dyn_shift_mode_params w. %1").arg(td).toStdString()<<"\n";
        return td;
    }
    auto child_agent_id = agent->agentId();
    bool ok = false;
    auto param_values = sfx_extract_vector(2, ok);
    std::vector<double> params;
    if (ok)
    {
        params.resize(param_values.size());
        for(int j = 0; j < param_values.size();j++)
        {
            params[j] = param_values[j];
        }
    }

    iagnt::Instagent::detach_to_dyn_shift_mode_params(child_agent_id, child_dyn_keyword, mode, params,(immediately == E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY) ? true : false , (bshift_dyn == 1)? true:false);

    // update error code
    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));
    if (dbgcode == 2)
    {
        std::cout << "scriptfunx_detach_to_dyn_shift_mode_params "
                  <<child_agent_id << " "
                  <<mode<<" "
                  <<child_dyn_keyword.toStdString() << " ";
        for(int j = 0; j < params.size();j++)
        {

            std::cout<<params[j]<<" ";
        }
        std::cout<<"\n";
    }
    return 0;

}
