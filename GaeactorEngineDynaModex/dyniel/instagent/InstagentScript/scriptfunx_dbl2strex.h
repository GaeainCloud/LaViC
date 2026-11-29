#ifndef EXPREXDBL2STREX_H
#define EXPREXDBL2STREX_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {
struct INSTAGENT_EXPORT scriptfunx_dbl2strex
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    scriptfunx_dbl2strex(): exprtk::igeneric_function<double>("TT",igenfunct_t::e_rtrn_string),ScriptContext()
    {}

    double operator()(std::string& result, parameter_list_t parameters);
};

}

#endif // EXPREXDBL2STR_H
