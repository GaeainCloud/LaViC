#include "scriptfunx_smd_operate_position.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstSensingMedia.h"
#include "InstagentUtilities.h"
#include "runningmodeconfig.h"
#include "easy/profiler.h"

double iagnt::scriptfunx_smd_operate_position::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 9) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto modsig  = sfx_extract_qstring(0);
    const auto tgtlon  = sfx_extract_number(1);
    const auto tgtlat  = sfx_extract_number(2);
    const auto tgthgt  = sfx_extract_number(3);
    const auto tgtref  = sfx_extract_integer(4);
    const auto distance  = sfx_extract_number(5);
    const auto wkmd    = sfx_extract_integer(6);
    generic_type& errorgt   = parameters[7];
    const auto dbgcode = sfx_extract_integer(8);

    auto agent = sfx_get_agent;


    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();

    auto smd = agent->sensingmedia_or_null(smdid);
    if (nullptr == smd)
    {
        double td = 19;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    else
    {
        if(smd->workingmode() != static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd))
        {
            double td = 19;
            memcpy(errorgt.data, &td, sizeof(td));
            return -1;
        }
        double agtlon = 0.0;
        double agtlat = 0.0;
        double agthgt = 0.0;
        int agtref = 0;

        double offsetx = 0.0;
        double offsety = 0.0;
        double offsetz = 0.0;

        double offsetrll = 0.0;
        double offsetpch = 0.0;
        double offsetyaw = 0.0;

        agent->position(agtlon, agtlat, agthgt, agtref);
        smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
        double pitch = smd->settings()->pch();
        double azimuth = smd->settings()->azm();
        double dis = smd->settings()->radius();
        if (tgtlon >= 0.0 && tgtlat >= 0.0)
        {
            pitch = iagnt::InstagentUtilities::lonlat_pitch(agtlon, agtlat, agthgt, tgtlon, tgtlat, tgthgt);
            azimuth = iagnt::InstagentUtilities::lonlat_azimuth(agtlon, agtlat, tgtlon, tgtlat);
        }
        if(distance > 0.0)
        {
            dis = distance;
        }
        smd->set_custom_radius(dis+500);

        smd->set_orientation_target(tgtlon, tgtlat, tgthgt);

        if (agent->mounting_parent() != nullptr)
        {
            if (agent->mounting_parent()->lifespan_status() != iagnt::AgentLifeSpanInValid)
            {
                agent->getOffsetRuntime(offsetx, offsety, offsetz, offsetrll, offsetpch, offsetyaw);
            }
        }

        smd->sense(agtlon, agtlat, agthgt, agtref, pitch, azimuth);

        smd->sense_update_immediately();

        double td = 0;
        memcpy(errorgt.data, &td, sizeof(td));
    }
    if (dbgcode == 2)
    {
        std::stringstream ss;
        ss<< "scriptfunx_smd_operate_position" <<" modsigll id "<< smdid<<" usage_type "<<(uint32_t)smd->usage_type()<<" tgtlon "<<tgtlon<<" tgtlat "<<tgtlat<< "\n";
        std::cout<<ss.str();
    }
    return 1;
}
