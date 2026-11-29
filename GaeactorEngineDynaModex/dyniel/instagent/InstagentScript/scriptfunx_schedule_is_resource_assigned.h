#ifndef scriptfunx_schedule_is_resource_assigned_H
#define scriptfunx_schedule_is_resource_assigned_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_schedule_is_resource_assigned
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
     * @brief scriptfunx_schedule_is_resource_assigned
     * var hasAssigned := schedule_is_resource_assigned('ParkingPath'，flightAgentId, err, dbg);
     * @param rScheduler keyword  S: string, the resource scheduler keyword
     * @param agentId             S: string, the agent Id that is assigned resource by current plugin
     * @param error code          T: integer, the error code
     *                               0 - good
     *                               1 - null agent
     *                               10 - bad rScheduler keyword
     *                               11 - rScheduler not found
     * @param  debugging code     T: integer, the debugging code
     * @return 
     */
    scriptfunx_schedule_is_resource_assigned() : exprtk::igeneric_function<double>("SSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_schedule_is_resource_assigned_H
