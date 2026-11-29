#ifndef scriptfunx_foo_H
#define scriptfunx_foo_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_foo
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
     * @brief scriptfunx_foo
     *
     *
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_foo() : exprtk::igeneric_function<double>("T"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_foo_H
