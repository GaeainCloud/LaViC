#ifndef scriptfunx_comm_upsert_contact_H
#define scriptfunx_comm_upsert_contact_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_comm_upsert_contact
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
     * @brief scriptfunx_comm_upsert_contact
     * comm_upsert_contact(fbb_bid, err, dbg);
     * @param  fbb_bid           S: string, the agentId
     * @param  error code        T: integer, the error code
     *                              0 - good
     *                              4 - bad contact addition
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_comm_upsert_contact() : exprtk::igeneric_function<double>("STT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_comm_upsert_contact_H
