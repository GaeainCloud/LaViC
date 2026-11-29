#ifndef scriptfunx_set_agent_lifespan_H
#define scriptfunx_set_agent_lifespan_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_lifespan
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_agent_lifespan
     * set_agent_lifespan(aid, alpha, speed, event, dbg);
     * @param  aid               S: string, the sensing media source aid
     * @param  lifespan          T: number, the status lifespan value  [0[running] / 1[stop step] / 2[stop step and clear res]]
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_lifespan() : exprtk::igeneric_function<double>("STT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_lifespa_H
