#ifndef scriptfunx_smd_create_with_H
#define scriptfunx_smd_create_with_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_smd_create_with
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    /**
     * @brief scriptfunx_smd_create_with
     * var modsig := smd_create_with(fldkwd, FMD_WKMD_REFLECT, dbg);
     * @param  fldkwd            S: integer, the field id
     * @param  wkmd              T: integer, the field media work mode
     * @param error code         T: integer, error code
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_smd_create_with()
        : exprtk::igeneric_function<double>("STTT", igenfunct_t::e_rtrn_string)
        , ScriptContext()
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};


}


#endif // scriptfunx_smd_create_with_H
