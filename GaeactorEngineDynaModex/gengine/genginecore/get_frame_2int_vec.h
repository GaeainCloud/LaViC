#ifndef GET_FRAME_2INT_VEC_H
#define GET_FRAME_2INT_VEC_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT get_frame_2int_vec
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief get_frame_2int_vec
     * get the 2 integers result by `param1` and `param2` from inframe, the inframe is loaded
     * by `set_frame_by_hex` before calling get_frame_2int_vec
     *
     * @param `param1`            S: string, the parameter1 name
     * @param `param2`            S: string, the parameter2 name
     * @param `return1`           S: scalar, the return1 value
     * @param `return2`           S: scalar, the return2 value
     * @param  debugging code     T: integer, the debugging code
     *
     * e.g.
     * var crsid := get_frame_2int_vec('PARAM_lon', 'PARAM_lat', lon, lat, 3);
     * which means extract the integer from inframe (loaded by set_frame_by_hex) as `string`
     * type w.r.t. parameter `PARAM_crsid` for example, the code 3 is a debugging code for
     * locate code issues
     *
     */
    get_frame_2int_vec() : exprtk::igeneric_function<double>("SSTTT"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // GET_FRAME_2INT_VEC_H
