#include "scriptfunx_flux_transfer.h"
#include "ScriptDefines.h"
#include "GaeaFlux.h"
#include "InstagentCommon.h"
#include "InstagentVariable.h"
#include "InstagentVariablePool.h"
#include "InstagentVariables.h"

double iagnt::scriptfunx_flux_transfer::operator()(parameter_list_t parameters)
{
    if (parameters.size() < 6) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    const auto agentRcvId       = sfx_extract_qstring(0);
    const auto current_varname  = sfx_extract_qstring(1);
    const auto target_varname   = sfx_extract_qstring(2);
    generic_type& valuefluxrate = parameters[3];
    generic_type& errgt         = parameters[4];
    const auto dbgcode          = sfx_extract_integer(5);


    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_flux_transfer" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    const auto agentSndId = QString::number(agent->agentId());
    auto& flux = gaeaflux::GaeaFlux::getInstance();

    if (current_varname.isEmpty()) {
        double td = 24;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    if (agent->vardefs()->has_vardef(current_varname)) {
        double td = 24;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    if (target_varname.isEmpty()) {
        double td = 25;
        memcpy(errgt.data, &td, sizeof(td));
        return 0;
    }

    auto flux_send = [&agent,
                      &flux,
                      &agentSndId,
                      &agentRcvId,
                      &current_varname,
                      &target_varname,
                      &valuefluxrate,
                      &sfx_extract_number,
                      &errgt](){
        switch (valuefluxrate.type) {
        case generic_type::e_scalar: {
            // perform command send
            auto fluxrate = sfx_extract_number(3);

            // get value from varpool in Agent, make the value change by flux rate
            auto var = agent->varpool()->get_var(current_varname);
            {
                // TODO: Transaction Required
                auto dt = agent->runtime_delta_t();
                auto flux = fluxrate * dt;
                auto var_current = var->data_d();
                var_current -= flux;
                var->set_data(var_current);
            }
            // send the value change order to target Agent to make the value change by flux rate
            // in target Agent varpool
            flux.fluxSend(agentSndId, agentRcvId, current_varname, target_varname, fluxrate);
            break;
        }
        case exprtk::type_store<double>::e_unknown:
            double td = 26;
            memcpy(errgt.data, &td, sizeof(td));
            break;
        }
    };

    flux_send();

    double td = 0;
    memcpy(errgt.data, &td, sizeof(td));

    return 0;

}
