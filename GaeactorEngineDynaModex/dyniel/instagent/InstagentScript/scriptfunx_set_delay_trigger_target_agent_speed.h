#ifndef scriptfunx_set_delay_trigger_target_agent_speed_H
#define scriptfunx_set_delay_trigger_target_agent_speed_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_delay_trigger_target_agent_speed
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_speed
     *
     * @param  agentidstr               S: string, the sensing media source aid
     * @param  delaytime             T: number, the scalar speed value
     * @param  speed             T: number, the scalar speed value
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_delay_trigger_target_agent_speed() : exprtk::igeneric_function<double>("STTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_speed_H
