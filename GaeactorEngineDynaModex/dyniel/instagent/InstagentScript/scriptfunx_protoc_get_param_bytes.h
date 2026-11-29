#ifndef scriptfunx_protoc_get_param_bytes_H
#define scriptfunx_protoc_get_param_bytes_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_protoc_get_param_bytes
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:

    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;
//    typedef typename generic_t::string_view string_t;

    /**
     * @brief scriptfunx_protoc_get_param_bytes
     *
     * @param  frame hextxt  S: string, frame hextxt
     * @param  engine name   S: string, engine name
     * @param  param name    S: string, the parameter name used in engine
     * @param  error code    T: integer, the error code
     * @param  debug code    T: integer, the debugging code
     * @return the hex value extracted
     */
    scriptfunx_protoc_get_param_bytes() : exprtk::igeneric_function<double>("SSSTT",
                                            igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};


}


#endif // scriptfunx_protoc_get_param_bytes_H
