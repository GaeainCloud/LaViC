#ifndef scriptfunx_smd_field_tmpl_exists_H
#define scriptfunx_smd_field_tmpl_exists_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_smd_field_tmpl_exists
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
     * @brief scriptfunx_smd_field_tmpl_exists
     * smd_exists(modsig, err, dbg);

     * @param  agentidstr            S: string, the field key or keyword
     * @param  fldkwd            S: string, the field key or keyword
     * @param  tmplmodsig            S: string, the sensing media assigned
     * @param  modsig            S: string, the sensingmedia modsig
     * @param  error code        T: integer, error code
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_smd_field_tmpl_exists()
        : exprtk::igeneric_function<double>("SSSSTT")
        , ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_smd_field_tmpl_exists_H
