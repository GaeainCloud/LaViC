#include "scriptfunx_smd_operate_orient.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"
#include "InstSensingMedia.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_operate_orient::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)


    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qba;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto modsig  = sfx_extract_qstring(0);
    const auto pitch   = sfx_extract_number(1);
    const auto azimuth = sfx_extract_number(2);
    const auto wkmd    = sfx_extract_integer(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    auto agent = sfx_get_agent;


    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();

    //to do  get smd by tmplkey
    auto smd = agent->sensingmedia_or_null(smdid);
    if (!smd)
    {
        double td = 19;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    else
    {
        double agtlon = 0.0;
        double agtlat = 0.0;
        double agthgt = 0.0;
        int agtref = 0;
        agent->position(agtlon, agtlat, agthgt, agtref);
        smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
        smd->set_orientation_override(pitch, azimuth);
        smd->sense(agtlon, agtlat, agthgt, agtref, pitch, azimuth);
        double td = 0;
        memcpy(errorgt.data, &td, sizeof(td));
    }

    if (dbgcode == 2)
    {
        std::cout << " scriptfunx_smd_operate_orient" << std::endl;
    }
    return 1;
}
