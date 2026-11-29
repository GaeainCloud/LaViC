#ifndef scriptfunx_dispatch_custom_msg_frame_H
#define scriptfunx_dispatch_custom_msg_frame_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_dispatch_custom_msg_frame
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
     * @brief scriptfunx_dispatch_custom_msg_frame
     * @param  agentId       S: string, the agent that extracting the variable, empty means self variable
     * @param  message code  T: integer, message code
     * @param  params        S: string, the params separated by `:`, e.g. "PARAM_x:PARAM_y"
     * @param  int values    ?: int/vector, the int / vector
     * @param  mode          T: integer, the mode code  1 :send data from InstagentVariablePool / 2 : send data from parameter 3
     * @param  error code    T: integer, the error code
     * @param  debug code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_dispatch_custom_msg_frame() : exprtk::igeneric_function<double>("STS?TTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);

private:

    QMap<QByteArray, QByteArray> updates;
};


}


#endif // scriptfunx_dispatch_custom_msg_frame_H
