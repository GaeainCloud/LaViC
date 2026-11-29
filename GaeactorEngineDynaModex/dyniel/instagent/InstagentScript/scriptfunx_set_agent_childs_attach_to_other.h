#ifndef scriptfunx_set_agent_childs_attach_to_other_H
#define scriptfunx_set_agent_childs_attach_to_other_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_childs_attach_to_other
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
     * @brief scriptfunx_set_agent_childs_attach_to_other
     * e.g. set_agent_var_number('20L', 'tkflnd', 2, err, dbg);
     * @param  agentidastr       S: string, the poi keyword, e.g. 20L
     * @param  agentidbstr      S: string, the variable name in poi
     * @param  feedback error    T: integer, the feedback error,
     *                              0 - no error, successful
     *                              1 - null agent
     *                              2 - null poi object
     *                              3 - null variable by name
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_childs_attach_to_other() : exprtk::igeneric_function<double>("SSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_agent_childs_attach_to_other_H
