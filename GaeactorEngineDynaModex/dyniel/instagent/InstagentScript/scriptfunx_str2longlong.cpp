#include "scriptfunx_str2longlong.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_str2longlong::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    string_t s(parameters[0]);
    std::string statename;
    for (std::size_t i = 0; i < s.size(); ++i)
    {
        statename += s[i];
    }
    int64_t result = std::atoll(statename.c_str());

    //std::cout <<"str2longlong "<<result<<std::endl;
    return result;
}
