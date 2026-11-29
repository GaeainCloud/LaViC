#ifndef scriptfunx_get_target_mean_location_H
#define scriptfunx_get_target_mean_location_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_target_mean_location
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
     * @brief scriptfunx_get_target_mean_location
     *
     * @param target id          S: string, the target id sensed by background sensors
     * @param filterparam        S: string, the param to filter the target id sensed by background sensors   "agentid"[only need match agentid] / "iffcode"[only need match iffcode] / "" "agentid_iffcode"[need match agentid and iffcode] / "all"[do not filter]
     * @param location vector    V: vector, the MEAN location of the target by all Sensors
     * @param error code         T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_target_mean_location() : exprtk::igeneric_function<double>("SSVTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_get_target_mean_location_H
