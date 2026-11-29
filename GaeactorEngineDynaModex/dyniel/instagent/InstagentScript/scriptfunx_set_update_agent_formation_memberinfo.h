#ifndef scriptfunx_set_update_agent_formation_memberinfo_H
#define scriptfunx_set_update_agent_formation_memberinfo_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_update_agent_formation_memberinfo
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
     * @brief scriptfunx_set_update_agent_formation_memberinfo
     * @param  agentIdstr       S: string, the poi keyword, e.g. 20L
     * @param  elementname       S: string, the poi keyword, e.g. 20L
     * @param  elementvalue       ?: string/double, the poi keyword, e.g. 20L
     * @param  debugging code    T: integer, the debugging code
     * @return
     */

    scriptfunx_set_update_agent_formation_memberinfo() : exprtk::igeneric_function<double>("SS?T"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_update_agent_formation_memberinfo_H
