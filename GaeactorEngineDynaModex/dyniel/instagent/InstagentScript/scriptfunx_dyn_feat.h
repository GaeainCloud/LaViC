#ifndef scriptfunx_dyn_feat_H
#define scriptfunx_dyn_feat_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_dyn_feat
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
     * @brief scriptfunx_dyn_feat
     * var curPathSrc := dyn_feat('curWps.wpsPathPlanner', err, dbg);
     *
     * @param  feature path      S: string, the feature extract path
     *                              curWps.wpsPathPlanner, the wpk pathplanner
     *                              curWps.wpsGenPOIs.first, the wpk wpsGenPOIs first
     *                              curWps.wpsGenPOIs.last, the wpk wpsGenPOIs last
     * @param  error code        T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_dyn_feat() : exprtk::igeneric_function<double>("STT", igenfunct_t::e_rtrn_string), ScriptContext()
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};


}


#endif // scriptfunx_dyn_feat_H
