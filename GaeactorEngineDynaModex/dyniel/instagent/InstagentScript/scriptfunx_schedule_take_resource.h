#ifndef scriptfunx_schedule_take_resource_H
#define scriptfunx_schedule_take_resource_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_schedule_take_resource
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    /**
     * @brief scriptfunx_schedule_take_resource
     * var rscKey := schedule_take_resource('ParkingPath', flightAgentId， rscType, err, dbg);
     *
     * @param rScheduler keyword  S: string, the resource scheduler keyword
     * @param agentId             S: string, the agent Id that is assigned resource by current plugin
     * @param rscType             T: integer, the resource type
     *                               0 - subagent
     *                               1 - variable
     *                               2 - field media/sensing medias
     *                               3 - poi
     *                               4 - waypoints
     *                               the same as enums below:
                                        RESOURCE_TYPE_SUBAGENT = 0,
                                        RESOURCE_TYPE_VARIABLE = 1,
                                        RESOURCE_TYPE_FLDMDSMD = 2,
                                        RESOURCE_TYPE___POI___ = 3,
                                        RESOURCE_TYPE_WAYPATH_ = 4
     * @param error code          T: integer, the error code
     *                               0 - good
     *                               1 - null agent
     *                               10 - bad rScheduler keyword
     *                               11 - rScheduler not found
     *                               12 - bad resource key returned
     *
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_schedule_take_resource() : exprtk::igeneric_function<double>("SSTTT", igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};


}


#endif // scriptfunx_schedule_take_resource_H
