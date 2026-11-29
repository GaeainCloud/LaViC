#ifndef EXPREXSTR2LONGLONG_H
#define EXPREXSTR2LONGLONG_H


#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_str2longlong
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_t::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    scriptfunx_str2longlong() : exprtk::igeneric_function<double>("S"),ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};
}


#endif // EXPREXINT2STR_H
