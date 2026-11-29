#ifndef SET_FRAME_BYTES_H
#define SET_FRAME_BYTES_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT set_frame_bytes
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief set_frame_str
     *
     * @param  param             S: string, the input parameter name,
     * @param  value             S: string, the value to update
     * @param  debugging code    T: integer, the debugging code
     *
     * e.g.
     * set_frame_bytes(param, value, 3);
     * which means update the param with value
     *
     */
    set_frame_bytes() : exprtk::igeneric_function<double>("SST"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // SET_FRAME_BYTES_H
