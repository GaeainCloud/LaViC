#ifndef scriptfunx_set_agent_dyn_shift_H
#define scriptfunx_set_agent_dyn_shift_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_agent_dyn_shift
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
     * @brief scriptfunx_set_agent_dyn_shift
     * var curPathSrc := dyn_shift('PursuerMission', 0, 'rootInit', err, dbg);
     *
     * @param  aid               S: string, the sensing media source aid
     * @param  dynamics name     S: string, the dynamics name iin iagnt dyn map
     * @param  wps mode          T: integer, the wps option
     *                               0 - use a wpk by keyword from agent
     *                               1 - use a wpk by keyword from agent with a transition
     *                                   (NOTE that the target dynamics should reimplement
     *                                    the mode related interfaces 'prepare mode', 'shift mode', etc,.)
     *                               2 - use last wps to build tangent transition
     *                               3 - use last wps and target to build transition
     * @param  wps keyword       S: string, the waypoint pack keyword
     *                               if wps mode is 0/1, the wps keyword is the waypoints keyword
     *                               if wps mode is 2, the wps keyword is not used
     *                               if wps mode is 3, the wps keyword is a variable name holding the
     *                                  target location in agent variable
     * @param  error code        T: integer, the error code
     *                               0 - good
     *                               1 - null agent
     *                               9 - shifted dynamics not found
     *                               20 - shifted dynamics not well prepared
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_set_agent_dyn_shift() : exprtk::igeneric_function<double>("SSTSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_set_agent_dyn_shift_H
