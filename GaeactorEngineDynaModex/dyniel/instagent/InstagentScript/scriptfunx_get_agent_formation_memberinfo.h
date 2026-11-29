#ifndef scriptfunx_get_agent_formation_memberinfo_H
#define scriptfunx_get_agent_formation_memberinfo_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_formation_memberinfo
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
     * @brief scriptfunx_get_agent_formation_memberinfo
     * @param  agentIdstr       S: string, the poi keyword, e.g. 20L
     * @param  elementname       S: string, the poi keyword, e.g. 20
     * @param  elementval_d       T: integer, the poi keyword, e.g. 20L
     * @param  statuscode       T: integer, the poi keyword, e.g. 20L
     * @param  debugging code    T: integer, the debugging code
     * @return
     */

    scriptfunx_get_agent_formation_memberinfo() : exprtk::igeneric_function<double>("SSTTT",igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_formation_memberinfo_H
