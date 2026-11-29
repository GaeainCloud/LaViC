#ifndef scriptfunx_dbg_print_H
#define scriptfunx_dbg_print_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_dbg_print
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_t::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    /**
     * @brief scriptfunx_dbg_print
     *
     * @param  input poi key     S: string, the poi key
     * @param  input poi keyword S: string, the poi keyword
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_dbg_print() : exprtk::igeneric_function<double>("SST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_dbg_print_H
