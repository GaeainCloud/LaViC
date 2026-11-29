#ifndef scriptfunx_set_delay_trigger_agent_action_H
#define scriptfunx_set_delay_trigger_agent_action_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_delay_trigger_agent_action
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_speed
     *
     * @param  agentidstr             S: string, the id agent
     * @param  actionname             S: string, the action name
     * @param  delay_time_ms             T: number, the scalar speed value
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_delay_trigger_agent_action() : exprtk::igeneric_function<double>("SSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_speed_H
