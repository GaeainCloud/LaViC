#ifndef scriptfunx_get_agent_var_waypoints_length_H
#define scriptfunx_get_agent_var_waypoints_length_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_var_waypoints_length
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    /**
     * @brief scriptfunx_get_agent_var_waypoints_length
     *
     * @param  agentId           S: string, the agent that extracting the variable, empty means self variable
     * @param  axnId           S: string, the agent that extracting the variable, empty means self variable
     * @param  waypointsvarname    S: string, the strings typed variable name
     * @param  error             T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return size
     */
    scriptfunx_get_agent_var_waypoints_length() : exprtk::igeneric_function<double>("SSSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_var_waypoints_length_H
