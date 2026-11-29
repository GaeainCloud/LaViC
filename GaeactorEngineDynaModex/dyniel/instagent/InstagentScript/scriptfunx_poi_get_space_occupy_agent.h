#ifndef scriptfunx_poi_get_space_occupy_agent_H
#define scriptfunx_poi_get_space_occupy_agent_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_poi_get_space_occupy_agent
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
     * @brief scriptfunx_poi_get_space_occupy_agent
     *
     *
     * @param  aid               S: string, the sensing media source aid
     * @return 
     */
    scriptfunx_poi_get_space_occupy_agent() : exprtk::igeneric_function<double>("STT",igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,parameter_list_t parameters);
};


}


#endif // scriptfunx_poi_get_space_occupy_agent_H
