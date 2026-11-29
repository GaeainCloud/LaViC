#ifndef scriptfunx_set_agent_var_location_ex_H
#define scriptfunx_set_agent_var_location_ex_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_var_location_ex
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;
    typedef typename generic_type::vector_view vector_t;

    /**
     * @brief scriptfunx_set_agent_var_location_ex
     * e.g. set_agent_var_string('20L', 'tkflnd', 2, err, dbg);
     * @param  poi keyword       S: string, the poi keyword, e.g. 20L
     * @param  the var name      S: string, the variable name in poi
     * @param  the var value     T: number, the variable value to update
     * @param  feedback error    T: integer, the feedback error,
     *                              0 - no error, successful
     *                              1 - null agent
     *                              2 - null poi object
     *                              3 - null variable by name
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_var_location_ex() : exprtk::igeneric_function<double>("SSVTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_agent_var_location_ex_H
