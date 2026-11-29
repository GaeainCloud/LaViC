#include "scriptfunx_str2int.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_str2int::operator ()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 1) return 0;

    string_t s(parameters[0]);
    std::string statename;
    for (std::size_t i = 0; i < s.size(); ++i)
    {
        statename += s[i];
    }
    int32_t result = std::atoi(statename.c_str());

    //std::cout <<"str2int "<<result<<std::endl;
    return result;
}
