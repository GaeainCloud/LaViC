#ifndef GET_FRAME_3INT_VEC_H
#define GET_FRAME_3INT_VEC_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT get_frame_3int_vec
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief get_frame_3int_vec
     *
     * @param `param1`            S: string, the parameter1 name
     * @param `param2`            S: string, the parameter2 name
     * @param `param3`            S: string, the parameter3 name
     * @param `return1`           S: scalar, the return1 value
     * @param `return2`           S: scalar, the return2 value
     * @param `return3`           S: scalar, the return3 value
     * @param  debugging code     T: integer, the debugging code
     *
     * e.g.
     * var crsid := get_frame_3int_vec('PARAM_x', 'PARAM_y', 'PARAM_z', x, y, z, 3);
     * which means extract 3 integer from inframe (loaded by set_frame_by_hex) and loade to
     * x, y, z. the 3 in parameter list is a debug code.
     *
     */
    get_frame_3int_vec() : exprtk::igeneric_function<double>("SSSTTTT"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // GET_FRAME_3INT_VEC_H
