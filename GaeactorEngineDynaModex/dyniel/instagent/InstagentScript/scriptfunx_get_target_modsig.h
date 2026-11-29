#ifndef scriptfunx_get_target_modsig_H
#define scriptfunx_get_target_modsig_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_get_target_modsig
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    typedef exprtk::igeneric_function<double> igenfunct_t;

    /**
     * @brief scriptfunx_get_target_modsig
     * @param  source agent id   S: string, wave source agent id
     * @param  modsig index      T: integer, modsig index
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_get_target_modsig()
        : exprtk::igeneric_function<double>("STT", igenfunct_t::e_rtrn_string)
        , ScriptContext()
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};


}


#endif // scriptfunx_get_target_modsig_H
