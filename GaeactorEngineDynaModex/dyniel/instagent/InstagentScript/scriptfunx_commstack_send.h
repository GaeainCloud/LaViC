#ifndef scriptfunx_commstack_send_H
#define scriptfunx_commstack_send_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_commstack_send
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
     * @brief scriptfunx_commstack_send
     * commstack_send(missileAgentId, // target agent Id
     *                  'General', // comm stack usage
     *                  'GENGINE_tracking_zFocPZTskxDn',  // engine keyname
     *                  'ff9aea27008b36410beaaaad4402030845ad1bffffffff0764773d8779f4119102000000002e12',
     *                  err,
     *                  dbg);
     *                  use the parameters above to build a sending frame to target comm stack
     * @param  agentId           S: string, the agentId of the target agent CommStack
     * @param  comm stack usage  S: string, the CommStack Usage
     * @param  gengine keyname   S: string, the frame protocol engine (gengine) keyed name,
     *                              universally unique
     * @param  frame_hextxt      S: string, the frame in hex text bytearray string
     * @param  error code        T: integer, the error code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_commstack_send() : exprtk::igeneric_function<double>("SSSSTT"), ScriptContext()
    {}

    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_commstack_send_H
