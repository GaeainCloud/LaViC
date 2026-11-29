#ifndef scriptfunx_bitwise_and_not_H
#define scriptfunx_bitwise_and_not_H


#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_bitwise_and_not
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    scriptfunx_bitwise_and_not() : exprtk::igeneric_function<double>("TT"),ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};
}


#endif // EXPREXINT2STR_H
