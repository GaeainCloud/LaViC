#ifndef scriptfunx_get_agent_dyn_lifespan_H
#define scriptfunx_get_agent_dyn_lifespan_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_dyn_lifespan
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_get_agent_dyn_lifespan
     * set_agent_lifespan(aid, alpha, speed, event, dbg);
     * @param  aid               S: string, the sensing media source aid
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_agent_dyn_lifespan() : exprtk::igeneric_function<double>("ST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_lifespa_H
