#ifndef scriptfunx_agent_speak_H
#define scriptfunx_agent_speak_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_agent_speak
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    /**
     * @brief scriptfunx_agent_speak
     * @param  agent speaking stuff    S: string, the speaking information
     * @param  agent error code        T: integer, the error code
     * @return 
     */
    scriptfunx_agent_speak() : exprtk::igeneric_function<double>("ST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_agent_speak_H
