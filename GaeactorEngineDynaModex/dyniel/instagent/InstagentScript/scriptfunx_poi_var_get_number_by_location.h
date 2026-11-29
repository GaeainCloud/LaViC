#ifndef scriptfunx_poi_var_get_number_by_location_H
#define scriptfunx_poi_var_get_number_by_location_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_poi_var_get_number_by_location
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
     * @brief scriptfunx_poi_var_get_number_by_location
     *e.g. var tkf1lnd2 := poi_var_get_number('20L', 'tkflnd', [lon,lat,hgt,ref], err, dbg)
     * @param  poi keyword       S: string, the poi keyword, e.g. 20L
     * @param  the var name      S: string, the variable name in poi
     * @param  location          V: vector for location
     * @param  error code        T: integer, the feedback error,
     *                              0 - no error, successful
     *                              1 - null agent
     *                              2 - null poi object
     *                              3 - null variable by name
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_poi_var_get_number_by_location() : exprtk::igeneric_function<double>("SSVTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_poi_var_get_number_by_location_H
