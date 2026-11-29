#include "scriptfunx_smd_recycle.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "../InstagentOodaChainLog.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_smd_recycle::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring
    const auto modsig    = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_smd_recycle" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smdid = modsig.toULongLong();
    iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_recycle_begin"),
                                              QStringLiteral("agent=%1 modsig_arg=%2 parsed_modsig=%3 dbg=%4")
                                                  .arg(agent->instagent_id())
                                                  .arg(modsig)
                                                  .arg(smdid)
                                                  .arg(dbgcode));
    auto smd = agent->sensingmedia_or_null(smdid);
    if (!smd) {
        iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_recycle_miss_smd"),
                                                  QStringLiteral("agent=%1 modsig_arg=%2 parsed_modsig=%3")
                                                      .arg(agent->instagent_id())
                                                      .arg(modsig)
                                                      .arg(smdid));
        double td = 19;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // update working mode to recycle
    const auto workingmode_before = smd->workingmode();
    const bool valid_before = smd->is_valid();
    smd->recycle();
    iagnt::debug::append_lavic_ooda_chain_log(QStringLiteral("script_smd_recycle_done"),
                                              QStringLiteral("agent=%1 smd=%2 modsig=%3 usage=%4 workingmode_before=%5 workingmode_after=%6 valid_before=%7 valid_after=%8")
                                                  .arg(agent->instagent_id())
                                                  .arg(smd->sensingmedia_ulid())
                                                  .arg(smd->modulation_sig())
                                                  .arg(static_cast<int>(smd->usage_type()))
                                                  .arg(static_cast<int>(workingmode_before))
                                                  .arg(static_cast<int>(smd->workingmode()))
                                                  .arg(valid_before ? 1 : 0)
                                                  .arg(smd->is_valid() ? 1 : 0));

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));

    if (dbgcode == 2) {
        std::cout << "scriptfunx_smd_recycle" <<" modsigll id "<< smdid<< std::endl;
    }
    return 0;

}
