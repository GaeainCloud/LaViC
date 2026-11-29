#include "scriptfunx_str2dbl.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_str2dbl::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    string_t s(parameters[0]);
    std::string statename;
    for (std::size_t i = 0; i < s.size(); ++i)
    {
        statename += s[i];
    }
    double result = std::atof(statename.c_str());
    //std::cout <<"str2dbl "<<result<<std::endl;
    return result;
}
