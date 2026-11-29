#ifndef scriptfunx_set_agent_smd_adjust_H
#define scriptfunx_set_agent_smd_adjust_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_smd_adjust
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;
    typedef typename generic_type::vector_view vector_t;

    /**
     * @brief scriptfunx_set_agent_smd_adjust
     * @param  agentidstr             S: string, the id agent
     * @param  fldkwd            S: string, the field key or keyword
     * @param  modsig            S: string, the sensing media assigned
     * @param  setvaluename             S: number, pch:azm:dpch:azm:radius
     * @param  setvalue             V: number, pch/azm/dpch/dazm/radius
     * @param error code         T: integer, error code
     * @param  debugging code    T: integer, the debugging code
     * @return
     */



    scriptfunx_set_agent_smd_adjust()
        : exprtk::igeneric_function<double>("SSSSVTTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_agent_smd_adjust_H
