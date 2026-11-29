#include "scriptfunx_set_agent_smd_adjust.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstSensingMediaTmpl.h"
#include "InstSensingMediaSettingsBase.h"
#include "InstagentCommon.h"
#include "GengineCommon.h"
#include "InstagentPool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_set_agent_smd_adjust::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto fldkey   = sfx_extract_qstring(1);
    const auto tmplmodsig   = sfx_extract_qstring(2);
    const auto params      = sfx_extract_qstring(3);
    const auto dvalues     = parameters[4];
    generic_type& errorgt   = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    ifldmd::InstFieldMedia * fldmd = agent->fieldmedia_or_null_by_fieldkey(fldkey);
    if (!fldmd) {
        double td = 16;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    auto smdtmpl = fldmd->sensingmediaTmpl_or_null(tmplmodsig);
    if (nullptr == smdtmpl)
    {
        double td = -1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    QString val_str;
    auto param_names = params.split(":");
    if(dvalues.type == generic_type::e_vector)
    {
        auto ok = false;
        auto param_values = sfx_extract_vector(3, ok);
        if (param_names.size() != param_values.size()) {
            double td = 7003;
            memcpy(errorgt.data, &td, sizeof(td));
            return td;
        }
        for (auto i = 0; i < param_names.size(); ++i)
        {
            const auto& param_name = param_names[i];
            double _val = param_values[i];

            if (dbgcode == 2)
            {
                val_str += QString("[%1:%2] ").arg(param_name).arg(_val);
            }

            if(param_name == AGENT_SMD_ADHUST_PCH)
            {
                smdtmpl->settings()->set_pch(_val);
            }
            else if(param_name == AGENT_SMD_ADHUST_AZM)
            {
                smdtmpl->settings()->set_azm(_val);
            }
            else if(param_name == AGENT_SMD_ADHUST_DPCH)
            {
                smdtmpl->settings()->set_dpch(_val);
            }
            else if(param_name == AGENT_SMD_ADHUST_DAZM)
            {
                smdtmpl->settings()->set_dazm(_val);
            }
            else if(param_name == AGENT_SMD_ADHUST_RADIUS)
            {
                smdtmpl->settings()->set_radius(_val);
            }
        }
    }

    if (dbgcode == 2)
    {
        std::cout << "scriptfunx_set_agent_smd_adjust" <<agentidstr.toStdString()<<" "
                  <<" fldkey "<<fldkey.toStdString()
                  <<" tmplmodsig "<<tmplmodsig.toStdString()
                  <<" value  "<< val_str.toStdString()<<"\n";
    }
    return 0.0;
}
