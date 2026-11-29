#ifndef scriptfunx_navigate_H
#define scriptfunx_navigate_H

#include "ScriptContext.h"
#include "exprtk.hpp"
#include "instagent_export_globals.h"

namespace iagnt {

struct INSTAGENT_EXPORT scriptfunx_navigate
    : public exprtk::igeneric_function<double>
    , public ScriptContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief scriptfunx_navigate
     *
     *
     * @param  dt                T: integer, the debugging code
     * @param  target lon        T: integer, the debugging code
     * @param  target lat        T: integer, the debugging code
     * @param  target hgt        T: integer, the debugging code
     *
     * @param  target refcode    T: integer, the debugging code
     * @param  target simtimestamp    T: integer, the debugging code
     * @param  debugging code    T: integer, the debugging code
     * @return 
     */
    scriptfunx_navigate() : exprtk::igeneric_function<double>("STTTTTT"), ScriptContext()
    {}

    /**
     * @brief operator ()
     * @param parameters
     * @return
     *     ProNavExitedGracefully = 0,
     *     ProNavExitedByExceedMaxOverload = 1,
     *     ProNavExitedByCloseEnough = 2,
     *     ProNavExitedByPursuerAlmostFreezed = 3
     */
    double operator()(parameter_list_t parameters);
};


}


#endif // scriptfunx_navigate_H
