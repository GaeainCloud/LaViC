#ifndef scriptfunx_set_agent_moving_H
#define scriptfunx_set_agent_moving_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_moving
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_agent_moving
     * set_agent_speed(aid, alpha, speed, event, dbg);
     * @param  aid               S: string, the sensing media source aid
     * @param  type             S: string, pause/resume
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_moving() : exprtk::igeneric_function<double>("SST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_speed_H
