#ifndef scriptfunx_get_agent_waypointsindex_H
#define scriptfunx_get_agent_waypointsindex_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_waypointsindex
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
     * @brief scriptfunx_get_agent_waypointsindex
     * var curPathSrc := dyn_shift('PursuerMission', 0, 'rootInit', err, dbg);
     *
     * @param  agent              S: string, the sensing media source aid
     * @param  type               S: integer, the waypointsindex to active
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_get_agent_waypointsindex() : exprtk::igeneric_function<double>("SST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_get_agent_waypointsindex_H
