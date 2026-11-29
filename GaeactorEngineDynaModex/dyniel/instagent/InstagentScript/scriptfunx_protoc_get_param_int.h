#ifndef scriptfunx_protoc_get_param_int_H
#define scriptfunx_protoc_get_param_int_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_protoc_get_param_int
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
     * @brief scriptfunx_protoc_get_param_int
     *
     * @param  frame hextxt  S: string, frame hextxt
     * @param  engine name   S: string, engine name
     * @param  param name    S: string, the parameter name used in engine
     * @param  error code    T: integer, the error code
     * @param  debug code    T: integer, the debugging code
     *
     * @return extracted integer value
     */
    scriptfunx_protoc_get_param_int() : exprtk::igeneric_function<double>("SSSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_protoc_get_param_int_H
