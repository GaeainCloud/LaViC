#include "scriptfunx_dbl2str.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_dbl2str::operator()(std::string& result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    result.clear();

    scalar_t s(parameters[0]);
    auto dbl = s.v_;
    result += std::to_string(dbl);

    //std::cout <<"result: "<<result<<std::endl;
    return double(0);
}
