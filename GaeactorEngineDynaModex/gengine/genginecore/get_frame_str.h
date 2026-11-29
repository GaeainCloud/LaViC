#ifndef GET_FRAME_STR_H
#define GET_FRAME_STR_H

#include "GengineFuncContext.h"
#include "exprtk.hpp"
#include "gengine_global.h"


namespace gng {

struct GENGINE_EXPORT get_frame_str
    : public exprtk::igeneric_function<double>
    , public GengineFuncContext
{
public:
    typedef exprtk::igeneric_function<double> igenfunct_t;
    typedef typename igenfunct_t::generic_type generic_t;
    typedef typename igenfunct_t::parameter_list_t parameter_list_t;
    typedef typename generic_t::string_view string_t;



    /**
     * @brief get_frame_str
     * get the integer result by `param` from inframe, the inframe is loaded by
     * `set_frame_by_hex` before calling get_frame_int
     *
     * @param `param`            S: string, the parameter name
     * @param  debugging code    T: integer, the debugging code
     *
     * e.g.
     * var crsid := get_frame_str('PARAM_crsid', 3);
     * which means extract the integer from inframe (loaded by set_frame_by_hex) as `string`
     * type w.r.t. parameter `PARAM_crsid` for example, the code 3 is a debugging code for
     * locate code issues, then return a string type value
     *
     */
    get_frame_str()
        : exprtk::igeneric_function<double>("ST",igenfunct_t::e_rtrn_string)
    {}

    double operator()(std::string& result,
                      parameter_list_t parameters);
};

}



#endif // GET_FRAME_STR_H
