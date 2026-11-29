#ifndef GET_FRAME_INT_H
#define GET_FRAME_INT_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT get_frame_int
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief get_frame_int
     * get the integer result by `param` from inframe, the inframe is loaded by
     * `set_frame_by_hex` before calling get_frame_int
     *
     * @param `param`            S: string, the parameter name
     * @param  debugging code    T: integer, the debugging code
     *
     * e.g.
     * var crsid := get_frame_int('PARAM_crsid', 3);
     * which means extract the integer from inframe (loaded by set_frame_by_hex) as `string`
     * type w.r.t. parameter `PARAM_crsid` for example, the code 3 is a debugging code for
     * locate code issues
     *
     */
    get_frame_int() : exprtk::igeneric_function<double>("ST"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // GET_FRAME_INT_H
