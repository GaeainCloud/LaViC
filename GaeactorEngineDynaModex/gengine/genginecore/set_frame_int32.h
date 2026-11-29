#ifndef SET_FRAME_INT32_H
#define SET_FRAME_INT32_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT set_frame_int32
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief set_frame_int32
     *
     * @param  param             S: string, the input parameter name,
     * @param  value             T: integer, the value to update
     * @param  debugging code    T: integer, the debugging code
     *
     * e.g.
     * set_frame_int32(param, value, 3);
     * which means update the param with value
     *
     */
    set_frame_int32() : exprtk::igeneric_function<double>("STT"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // SET_FRAME_INT32_H
