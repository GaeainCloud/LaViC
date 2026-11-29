#ifndef scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids_H
#define scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids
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
     * @brief scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids
     *
     * @param  agentId           S: string, the agent that extracting the variable, empty means self variable
     * @param  stringsvarname    S: string, the strings typed variable name
     * @param  error             T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids() : exprtk::igeneric_function<double>("SSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_agent_var_strings_by_graphroute_neighbors_ids_H
