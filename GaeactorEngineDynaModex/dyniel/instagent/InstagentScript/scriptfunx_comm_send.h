#ifndef scriptfunx_comm_send_H
#define scriptfunx_comm_send_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_comm_send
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
     * @brief scriptfunx_comm_send
     * comm_send(flightAgentId, 'actions', 'goAround', '', err, dbg);
     * @param  agentId           S: string, the agentId
     * @param  topic             S: string, the topic
     *                                      waypoints,
     *                                      actions,
     *                                      variables
     * @param  subtopic          S: string, the subtopic
     * @param  params            ?: string/number/vector, the parameters could
     *                               be a string or a number or a vector
     * @param  error code        T: integer, the error code
     *                              0 - good
     *                              4 - bad contact connection
     *                              5 - empty topic
     *                              6 - empty subtopic
     *                              7 - subtopic unsupported in `waypoints`
     *                              8 - resource not found
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_comm_send() : exprtk::igeneric_function<double>("SSS?TT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_comm_send_H
