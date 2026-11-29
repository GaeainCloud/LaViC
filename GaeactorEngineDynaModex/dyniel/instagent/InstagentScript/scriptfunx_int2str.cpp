#include "scriptfunx_int2str.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_int2str::operator()(std::string& result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    result.clear();

    scalar_t s(parameters[0]);
    auto d = s.v_;
    result += std::to_string(static_cast<int>(d));
    //std::cout <<"int2str "<<result<<std::endl;
    return int(0);
}
