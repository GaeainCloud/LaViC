#ifndef scriptfunx_absolute_hgt_H
#define scriptfunx_absolute_hgt_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"
class DemserviceStandalone;
namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_absolute_hgt
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_absolute_hgt
     *
     *
     * @param  debugging code    T: integer, the debugging code
     * @return
     */
    scriptfunx_absolute_hgt() : exprtk::igeneric_function<double>("T"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);

private:

    DemserviceStandalone* demservice_standalone = nullptr;
};


}


#endif // scriptfunx_absolute_hgt_H
