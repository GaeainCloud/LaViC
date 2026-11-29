#include "scriptfunx_set_append_formation.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_append_formation::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationsig  = sfx_extract_qstring(0);
    const auto formationcode  = sfx_extract_qstring(1);
    const auto dbgcode = sfx_extract_integer(2);

    iagnt::InstagentFormationsPool::instance().append_formation(formationsig,formationcode);

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_set_append_formation" <<formationsig.toStdString() <<"\n";
    }
    return 0;
}
