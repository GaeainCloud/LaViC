#ifndef scriptfunx_set_target_modsig_H
#define scriptfunx_set_target_modsig_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_set_target_modsig
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_set_target_modsig
     *
     * @param  source agent id   S: string, wave source agent id
     * @param  modsig id         S: string, modsig id
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_set_target_modsig()
        : exprtk::igeneric_function<double>("SST")
        , ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}



#endif // scriptfunx_set_target_modsig_H
