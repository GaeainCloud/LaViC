#ifndef scriptfunx_protoc_set_param_double_H
#define scriptfunx_protoc_set_param_double_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_protoc_set_param_double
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
     * @brief scriptfunx_protoc_set_param_double
     *
     * @param  frame hextxt  S: string, frame hextxt
     * @param  engine name   S: string, engine name
     * @param  params        S: string, the params separated by `:`, e.g. "PARAM_x:PARAM_y"
     * @param  double values ?: double/vector, the double / vector
     * @param  error code    T: integer, the error code
     * @param  debug code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_protoc_set_param_double() : exprtk::igeneric_function<double>("SSS?TT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);

private:

    QMap<QByteArray, QByteArray> updates;
};


}


#endif // scriptfunx_protoc_set_param_double_H
