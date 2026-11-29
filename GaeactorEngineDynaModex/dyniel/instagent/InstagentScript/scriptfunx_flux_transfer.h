#ifndef scriptfunx_flux_transfer_H
#define scriptfunx_flux_transfer_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_flux_transfer
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;
    typedef typename generic_type::vector_view vector_t;

    /**
     * @brief scriptfunx_flux_transfer
     * flux_transfer(targetAgentId, 'oil_qty', 'oil_qty', valuefluxrate, err, dbg);
     * @param  targetAgentId     S: string, the target agentId that accept the variable flux
     * @param  current_varname   S: string, the current variable name
     * @param  target_varname    S: string, the target variable name
     * @param  valuefluxrate     T: string/number, the flux variable value could
     *                               be an integer or a number, this will lead to
     *                               oil_qty - valuefluxrate * deltaT
     *                               AND
     *                               oil_qty + valuefluxrate * deltaT
     * @param  error code        T: integer, the error code
     *                              0 - good
     *                              1 - bad agent
     *                              24 - bad current variable name
     *                              25 - bad target variable name
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_flux_transfer() : exprtk::igeneric_function<double>("SSSTTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_flux_transfer_H
