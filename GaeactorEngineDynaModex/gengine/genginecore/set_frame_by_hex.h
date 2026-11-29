#ifndef SET_FRAME_BY_HEX_H
#define SET_FRAME_BY_HEX_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT set_frame_by_hex
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef typename exprtk::igeneric_function<double>::parameter_list_t
        parameter_list_t;

    /**
     * @brief set_frame_by_hex
     * load frame to context storage bay as inframe
     *
     * @param  inframe           S: string, the input frame in hex string (human-readable hex),
     * @param  debugging code    T: integer, the debugging code
     *
     * e.g.
     * set_frame_by_hex(inframe, 3);
     * which means load the inframe to the context for further reparse by other functions
     *
     */
    set_frame_by_hex() : exprtk::igeneric_function<double>("ST"), GengineFuncContext()
    {}

    double operator()(parameter_list_t parameters);
};

}



#endif // SET_FRAME_BY_HEX_H
