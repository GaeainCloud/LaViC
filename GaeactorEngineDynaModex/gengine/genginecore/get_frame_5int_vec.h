#ifndef GET_FRAME_5INT_VEC_H
#define GET_FRAME_5INT_VEC_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT get_frame_5int_vec
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief get_frame_5int_vec
     *
     * @param `param1`            S: string, the parameter1 name
     * @param `param2`            S: string, the parameter2 name
     * @param `param3`            S: string, the parameter3 name
     * @param `param4`            S: string, the parameter4 name
     * @param `param5`            S: string, the parameter5 name
     * @param `return1`           S: scalar, the return1 value
     * @param `return2`           S: scalar, the return2 value
     * @param `return3`           S: scalar, the return3 value
     * @param `return4`           S: scalar, the return4 value
     * @param `return5`           S: scalar, the return5 value
     * @param  debugging code     T: integer, the debugging code
     *
     * e.g.
     * var crsid := get_frame_5int_vec('PARAM_1', 'PARAM_2', 'PARAM_3', 'PARAM_4', 'PARAM_5', v1, v2, v3, v4, v5, 3);
     * which means extract 5 integer from inframe (loaded by set_frame_by_hex) and load to v1, v2, v3, v4, v5
     *
     */
    get_frame_5int_vec() : exprtk::igeneric_function<double>("SSSSSTTTTTT"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // GET_FRAME_5INT_VEC_H
