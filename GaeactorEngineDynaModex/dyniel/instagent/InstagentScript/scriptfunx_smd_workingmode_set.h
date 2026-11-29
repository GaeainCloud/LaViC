#ifndef scriptfunx_smd_workingmode_set_H
#define scriptfunx_smd_workingmode_set_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_smd_workingmode_set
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
     * @brief scriptfunx_smd_workingmode_set
     * smd_workingmode_set(modsig, wkmd, dbg);
     * @param  modsig            S: string,modsig
     * @param  wkmd              T: integer, fmd work mode
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_smd_workingmode_set() : exprtk::igeneric_function<double>("STT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_smd_workingmode_set_H
