#ifndef scriptfunx_get_agent_speed_last_nonzero_H
#define scriptfunx_get_agent_speed_last_nonzero_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"
class DemserviceStandalone;
namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_agent_speed_last_nonzero
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_get_agent_speed_last_nonzero
     *
     *
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_get_agent_speed_last_nonzero() : exprtk::igeneric_function<double>("ST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);

private:

    DemserviceStandalone* demservice_standalone = nullptr;
};


}


#endif // scriptfunx_get_agent_speed_last_nonzero_H
