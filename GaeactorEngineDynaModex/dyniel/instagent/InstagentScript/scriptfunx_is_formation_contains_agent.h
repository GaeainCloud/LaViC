#ifndef scriptfunx_is_formation_contains_agent_H
#define scriptfunx_is_formation_contains_agent_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_is_formation_contains_agent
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
     * @brief scriptfunx_is_formation_contains_agent
     * @param  fromationsig       S: string, the poi keyword, e.g. 20L
     * @param  agentid       S: string, the poi keyword, e.g. 20L
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_is_formation_contains_agent() : exprtk::igeneric_function<double>("SST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_is_formation_contains_agent_H
