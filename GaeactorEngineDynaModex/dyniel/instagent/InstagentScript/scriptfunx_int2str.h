#ifndef EXPREXINT2STR_H
#define EXPREXINT2STR_H


#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_int2str
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_t::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    scriptfunx_int2str() : exprtk::igeneric_function<double>("T",igenfunct_t::e_rtrn_string),ScriptContext()
    {}

    double operator()(std::string& result, parameter_list_t parameters);
};
}


#endif // EXPREXINT2STR_H
