#include "scriptfunx_smd_field_tmpl_recycle.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "../InstagentOodaChainLog.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_field_tmpl_recycle::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring

    const auto agentidstr   = sfx_extract_qstring(0);
    const auto fldkey   = sfx_extract_qstring(1);
    const auto tmplmodsig   = sfx_extract_qstring(2);
    const auto modsig    = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_field_tmpl_recycle" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();
    iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_field_tmpl_recycle_begin"),
                                              QStringLiteral("agent=%1 other_agent=%2 fldkey=%3 tmpl=%4 modsig_arg=%5 parsed_modsig=%6 dbg=%7")
                                                  .arg(agent->instagent_id())
                                                  .arg(agentidstr)
                                                  .arg(fldkey)
                                                  .arg(tmplmodsig)
                                                  .arg(modsig)
                                                  .arg(smdid)
                                                  .arg(dbgcode));
    auto smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldkey,tmplmodsig, smdid);
    if (nullptr == smd)
    {
        smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldkey,tmplmodsig, agentidstr.toULongLong(), smdid);
        if (nullptr != smd)
        {
            smd->remove_modsig_association(agentidstr.toULongLong(), smdid);
            iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_field_tmpl_recycle_assoc_hit"),
                                                      QStringLiteral("agent=%1 other_agent=%2 smd=%3 modsig=%4 assoc_empty=%5")
                                                          .arg(agent->instagent_id())
                                                          .arg(agentidstr)
                                                          .arg(smd->sensingmedia_ulid())
                                                          .arg(smd->modulation_sig())
                                                          .arg(smd->is_modsig_association_empty() ? 1 : 0));
        }
    }
    if (nullptr == smd)
    {
        iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_field_tmpl_recycle_miss_smd"),
                                                  QStringLiteral("agent=%1 other_agent=%2 fldkey=%3 tmpl=%4 modsig=%5")
                                                      .arg(agent->instagent_id())
                                                      .arg(agentidstr)
                                                      .arg(fldkey)
                                                      .arg(tmplmodsig)
                                                      .arg(smdid));
        double td = 19;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    if(smd->is_modsig_association_empty())
    {
        // update working mode to recycle
        const auto workingmode_before = smd->workingmode();
        const bool valid_before = smd->is_valid();
        smd->recycle();
        iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_field_tmpl_recycle_done"),
                                                  QStringLiteral("agent=%1 smd=%2 modsig=%3 usage=%4 workingmode_before=%5 workingmode_after=%6 valid_before=%7 valid_after=%8")
                                                      .arg(agent->instagent_id())
                                                      .arg(smd->sensingmedia_ulid())
                                                      .arg(smd->modulation_sig())
                                                      .arg(static_cast<int>(smd->usage_type()))
                                                      .arg(static_cast<int>(workingmode_before))
                                                      .arg(static_cast<int>(smd->workingmode()))
                                                      .arg(valid_before ? 1 : 0)
                                                      .arg(smd->is_valid() ? 1 : 0));
    }
    else
    {
        iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_field_tmpl_recycle_skip_assoc"),
                                                  QStringLiteral("agent=%1 smd=%2 modsig=%3 usage=%4 assoc_empty=0 valid=%5 workingmode=%6")
                                                      .arg(agent->instagent_id())
                                                      .arg(smd->sensingmedia_ulid())
                                                      .arg(smd->modulation_sig())
                                                      .arg(static_cast<int>(smd->usage_type()))
                                                      .arg(smd->is_valid() ? 1 : 0)
                                                      .arg(static_cast<int>(smd->workingmode())));
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));

    if (dbgcode == 2) {
        std::cout << "scriptfunx_smd_field_tmpl_recycle" <<" modsigll id "<< smdid<< std::endl;
    }
    return 0;

}
