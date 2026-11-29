#ifndef scriptfunx_get_agent_var_waypoints_H
#define scriptfunx_get_agent_var_waypoints_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_var_waypoints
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
    typedef exprtk::igeneric_function<double> igenfunct_t;

    /**
     * @brief scriptfunx_get_agent_var_waypoints
     *
     * @param  agentId           S: string, the agent that extracting the variable, empty means self variable
     * @param  axnId           S: string, the agent that extracting the variable, empty means self variable
     * @param  varname           S: string, the strings typed variable name
     * @param  mode             T: integer, the index to get
     * @param  count             T: integer, the index to get
     * @param  waypoints             V: vector, the buffer to save waypoints
     * @param  error             T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_agent_var_waypoints() : exprtk::igeneric_function<double>("SSSTTVTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_var_waypoints_H
