#ifndef scriptfunx_poi_is_matching_keyword_H
#define scriptfunx_poi_is_matching_keyword_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_poi_is_matching_keyword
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
     * @brief scriptfunx_poi_is_matching_keyword
     *
     * @param  input poi key     S: string, the poi key
     * @param  input poi keyword S: string, the poi keyword
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_poi_is_matching_keyword() : exprtk::igeneric_function<double>("SST"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_poi_is_matching_keyword_H
