#ifndef scriptfunx_is_navigating_H
#define scriptfunx_is_navigating_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_is_navigating
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_is_navigating
     *
     *
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_is_navigating() : exprtk::igeneric_function<double>("T"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_is_navigating_H
