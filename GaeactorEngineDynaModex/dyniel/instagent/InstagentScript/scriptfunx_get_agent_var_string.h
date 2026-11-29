#ifndef scriptfunx_get_agent_var_string_H
#define scriptfunx_get_agent_var_string_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_var_string
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    typedef exprtk::igeneric_function<double> igenfunct_t;


    /**
     * @brief scriptfunx_get_agent_var_string
     * e.g. var tkf1lnd2 := get_agent_var_string('20L', 'tkflnd', err, dbg)
     * @param  poi keyword       S: string, the poi keyword, e.g. 20L
     * @param  the var name      S: string, the variable name in poi
     * @param  feedback error    T: integer, the feedback error,
     *                              0 - no error, successful
     *                              1 - null agent
     *                              2 - null poi object
     *                              3 - null variable by name
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_agent_var_string() : exprtk::igeneric_function<double>("SSTT",igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_var_string_H
