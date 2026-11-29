#include "scriptfunx_smd_workingmode_set.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"
#include "InstSensingMedia.h"
#include "InstagentUtilities.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_workingmode_set::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto modsig  = sfx_extract_qstring(0);
    const auto wkmd    = sfx_extract_integer(1);
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_workingmode_set" << std::endl;
    }

    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
                return 0;
    }

    auto smdid = modsig.toULongLong();

    auto smd = agent->sensingmedia_or_null(smdid);
    if (!smd) {
                return 0;
    } else {
        auto oldworkingmode = smd->workingmode();
        if(oldworkingmode != static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd))
        {
            smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
            smd->workingmode_update_immediately();
        }
        if (dbgcode == 2) {
            std::cout << "scriptfunx_smd_workingmode_set" <<" modsigll id "<< smdid<<" wkmd "<<wkmd<< std::endl;
        }
        return 1;
    }

}
