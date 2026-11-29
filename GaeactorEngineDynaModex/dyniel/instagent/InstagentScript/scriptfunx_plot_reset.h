#ifndef scriptfunx_PLOT_RESET_H
#define scriptfunx_PLOT_RESET_H


#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_plot_reset
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_t::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    scriptfunx_plot_reset() : exprtk::igeneric_function<double>("T"),ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};
}


#endif // EXPREXINT2STR_H
