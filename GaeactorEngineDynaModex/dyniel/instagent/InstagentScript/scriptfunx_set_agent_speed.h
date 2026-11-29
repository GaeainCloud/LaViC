#ifndef scriptfunx_set_agent_speed_H
#define scriptfunx_set_agent_speed_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_speed
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_agent_speed
     * set_agent_speed(aid, alpha, speed, event, dbg);
     * @param  aid               S: string, the sensing media source aid
     * @param  alpha             S: string, the sensing media id
     * @param  speed             T: number, the scalar speed value
     * @param  event             T: number, the event,
     *                              1 - add event
     *                              2 - remove event
     *                              3 - update event
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_speed() : exprtk::igeneric_function<double>("SSTTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_speed_H
