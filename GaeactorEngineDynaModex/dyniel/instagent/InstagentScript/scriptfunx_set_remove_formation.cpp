#include "scriptfunx_set_remove_formation.h"
#include "ScriptDefines.h"
#include "InstagentPool.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_set_remove_formation::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;
    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto formationsig  = sfx_extract_qstring(0);
    const auto formationType = sfx_extract_integer(1);
    const auto dbgcode = sfx_extract_integer(2);

    if(formationType == 1)
    {
        iagnt::InstagentFormationsPool::instance().remove_formation_bysig(formationsig);
    }
    else
    {
        iagnt::InstagentFormationsPool::instance().remove_formation_bycode(formationsig);
    }
    if (dbgcode == 2) {
        std::cout << "Debugging Context: scriptfunx_set_remove_formation" <<formationsig.toStdString()<< "\n";
    }
    return 0;
}
