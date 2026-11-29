#include "scriptfunx_smd_field_tmpl_operate_position.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstagentCommon.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstSensingMedia.h"
#include "InstagentUtilities.h"
#include "runningmodeconfig.h"
#include "easy/profiler.h"
#include <QtMath>
double iagnt::scriptfunx_smd_field_tmpl_operate_position::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 12) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto fldkey   = sfx_extract_qstring(1);
    const auto tmplmodsig   = sfx_extract_qstring(2);
    const auto modsig  = sfx_extract_qstring(3);
    const auto tgtlon  = sfx_extract_number(4);
    const auto tgtlat  = sfx_extract_number(5);
    const auto tgthgt  = sfx_extract_number(6);
    const auto tgtref  = sfx_extract_integer(7);
    const auto distance  = sfx_extract_number(8);
    const auto wkmd    = sfx_extract_integer(9);
    generic_type& errorgt   = parameters[10];
    const auto dbgcode = sfx_extract_integer(11);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_field_tmpl_operate_position" << std::endl;
    }

    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    auto smd_operate_position=[&](ifldmd::InstSensingMedia * smd)
    {
        if(smd == nullptr)
        {
            return;
        }

        double agtlon = 0.0;
        double agtlat = 0.0;
        double agthgt = 0.0;
        int agtref = 0;

        agent->position(agtlon, agtlat, agthgt, agtref);
        smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
        double dis = smd->settings()->radius();
        if(distance > 0.0)
        {
            dis = distance+500;
        }
        // A negative distance means orientation-only. Keep the template radius so
        // sensing ADD/UPDATE/REMOVE remains authoritative for range transitions.
        smd->set_custom_radius(dis);
        if (agentidstr.isEmpty() || agentidstr == QStringLiteral("0"))
        {
            smd->clear_orientation_override();
        }
        else
        {
            smd->set_orientation_target(tgtlon, tgtlat, tgthgt);
        }

        double td = 0;
        memcpy(errorgt.data, &td, sizeof(td));
    };
    if(modsig.isEmpty())
    {
        ifldmd::InstFieldMedia * targetfieldmedia = agent->fieldmedia_or_null_by_fieldkey(fldkey);
        if(nullptr == targetfieldmedia)
        {
            double td = 20;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        ifldmd::InstSensingMediaTmpl * targetsensingmediaTmpl = targetfieldmedia->sensingmediaTmpl_or_null(tmplmodsig);
        if(nullptr == targetsensingmediaTmpl)
        {
            double td = 21;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }

        QList<ifldmd::SensingMediaIdType> smd_modsiglist = targetsensingmediaTmpl->sensing_media_modsigs_ordered();

        if(smd_modsiglist.empty())
        {
            double td = 22;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        else
        {
            for(int i = 0; i < smd_modsiglist.size(); i++)
            {
                auto smd = targetsensingmediaTmpl->sensing_media_or_null(smd_modsiglist.at(i));
                if (smd)
                {
                    smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
                    smd_operate_position(smd);
                    if (dbgcode == 2)
                    {
                        std::stringstream ss;
                        ss<< "scriptfunx_smd_field_tmpl_operate_position" <<" modsigll id "<< smd_modsiglist.at(i)<<" usage_type "<<(uint32_t)smd->usage_type()<<" tgtlon "<<tgtlon<<" tgtlat "<<tgtlat<< "\n";
                        std::cout<<ss.str();
                    }
                }
            }
        }
    }
    else
    {
        auto smdid = modsig.toULongLong();

        auto smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldkey,tmplmodsig, smdid);
        if (nullptr == smd)
        {
            smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldkey,tmplmodsig,agentidstr.toULongLong(),  smdid);
        }
        if (nullptr == smd)
        {
            double td = 19;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        else
        {
            smd->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd));
            smd_operate_position(smd);
        }

        if (dbgcode == 2)
        {
            std::stringstream ss;
            ss<< "scriptfunx_smd_field_tmpl_operate_position" <<" modsigll id "<< smdid<<" usage_type "<<(uint32_t)smd->usage_type()<<" tgtlon "<<tgtlon<<" tgtlat "<<tgtlat<< "\n";
            std::cout<<ss.str();
        }
    }
    return 1;
}
