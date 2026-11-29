#ifndef scriptfunx_protoc_set_param_str_H
#define scriptfunx_protoc_set_param_str_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_protoc_set_param_str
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
     * @brief scriptfunx_protoc_set_param_str
     *
     * @param  frame hextxt  S: string, frame hextxt
     * @param  engine name   S: string, engine name
     * @param  params        S: string, the params separated by `:`, e.g. "PARAM_s1:PARAM_s2"
     * @param  string values S: string, the string values separated by `:`, e.g. "aaaaa:bbbbb"
     * @param  error code    T: integer, the error code
     * @param  debug code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_protoc_set_param_str() : exprtk::igeneric_function<double>("SSSSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);

private:

    QMap<QByteArray, QByteArray> updates;

};


}


#endif // scriptfunx_protoc_set_param_str_H
