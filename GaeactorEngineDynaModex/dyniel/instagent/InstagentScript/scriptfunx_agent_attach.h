#ifndef scriptfunx_agent_attach_H
#define scriptfunx_agent_attach_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_agent_attach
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
     * @brief scriptfunx_agent_attach
     * var dummy := agent_attach('child_agent_id', err, dbg);
     * @param  child_agent_id    S: string, the agentId
     * @param  err               T: integer, the error code
     *                              0 - good
     *                              4 - bad contact addition
     * @param  dbg               T: integer, the debugging code
     * @return 
     */
    scriptfunx_agent_attach() : exprtk::igeneric_function<double>("STT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_agent_attach_H
