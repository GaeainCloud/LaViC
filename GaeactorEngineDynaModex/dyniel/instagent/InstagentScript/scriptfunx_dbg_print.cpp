#include "scriptfunx_dbg_print.h"
#include "ScriptDefines.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_dbg_print::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto title_str = sfx_extract_qstring(0);
    const auto dbg_str = sfx_extract_qstring(1);
    const auto dbg_integer = sfx_extract_number(2);
    std::stringstream ss;
    ss<<"debug info ---------------- "<<title_str.toStdString()<<" "<<dbg_str.toStdString()<<" "<<dbg_integer;
    TRACE_LOG_PRINT_EX2(ss);
    std::cout<<ss.str()<<"\n";
    return 0;
}
