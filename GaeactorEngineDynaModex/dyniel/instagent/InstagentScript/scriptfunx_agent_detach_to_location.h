#ifndef scriptfunx_agent_detach_to_location_H
#define scriptfunx_agent_detach_to_location_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_agent_detach_to_location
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
     * @brief scriptfunx_agent_detach_to_location
     * parent agent provokes to detach a child agent
     * var dummy := agent_detach('child_agent_id', 'child_dyn_keyword', 'child_wpk_keyword', err, dbg);
     * @param  child_agent_id    S: string, the child agentId
     * @param  child_dyn_keyword S: string, the child agent dynamics
     * @param  child_wpk_keyword S: string, the waypoint pack keyword of child agent
     * @param  err               T: integer, the error code
     *                              0 - good
     *                              4 - bad contact addition
     * @param  dbg               T: integer, the debugging code
     * @return 
     */
    scriptfunx_agent_detach_to_location() : exprtk::igeneric_function<double>("SSSVTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_agent_detach_to_location_H
