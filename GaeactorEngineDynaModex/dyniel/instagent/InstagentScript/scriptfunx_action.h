#ifndef scriptfunx_action_H
#define scriptfunx_action_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_action
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_action
     *
     *
     * @param  action id
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_action() : exprtk::igeneric_function<double>("ST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_action_H
