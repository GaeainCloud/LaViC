#ifndef scriptfunx_get_agent_child_H
#define scriptfunx_get_agent_child_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_child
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
     * @brief scriptfunx_get_agent_child
     * @param  agentid       S: string, the poi keyword, e.g. 20L
     * @param  type       S: string, the poi keyword, e.g. 20L
     * @param  subagentid       S: string, the poi keyword, e.g. 20L
     * @param  size/index    T: integer, the debugging code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_agent_child() : exprtk::igeneric_function<double>("SSSTT",igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_child_H
