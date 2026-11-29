#include "scriptfunx_bitwise_and.h"
#include "ScriptDefines.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_bitwise_and::operator ()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 2) return 0;

    def_sfx_extract_integer;
    const auto a = sfx_extract_integer(0);
    const auto b = sfx_extract_integer(1);


    int32_t result = a & b;;

    //std::cout <<"bitwise_and "<<result<<std::endl;
    return result;
}
