#include "scriptfunx_str_startwith.h"
#include "ScriptDefines.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_str_startwith::operator ()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 2) return 0;

    def_sfx_extract_qstring;
    const auto srcstr   = sfx_extract_qstring(0);
    const auto startstr   = sfx_extract_qstring(1);

    if(srcstr.startsWith(startstr))
    {
        return 1.0;
    }
    return 0.0;
}
