#include "scriptfunx_smd_exists.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_exists::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto modsig    = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_exists" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();

    auto result = agent->sensingmedia_or_null(smdid) != nullptr ? 1 : 0;
    if (dbgcode == 2) {
            std::cout << "scriptfunx_smd_exists" <<" smdid id "<< smdid<<" result "<<result<< std::endl;
    }
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return result;

}
