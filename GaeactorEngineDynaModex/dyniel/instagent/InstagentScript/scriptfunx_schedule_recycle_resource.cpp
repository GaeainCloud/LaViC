#include "scriptfunx_schedule_recycle_resource.h"
#include "ScriptDefines.h"
#include "ResourceSchedulerBase.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_schedule_recycle_resource::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 4) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto rschdlr_kwd = sfx_extract_qstring(0);
    const auto agentId = sfx_extract_qstring(1);
    generic_type& gt   = parameters[2];
    const auto dbgcode = sfx_extract_integer(3);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_schedule_is_resource_assigned" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    if (rschdlr_kwd.trimmed().isEmpty()) {
        double td = 10;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    auto rSchdlr = agent->rscheduler_or_null(rschdlr_kwd);
    if (!rSchdlr) {
        double td = 11;
        memcpy(gt.data, &td, sizeof(td));
        return 0;
    }

    auto error = 0;
    rSchdlr->recycle_resource(agentId, error);

    if (error != 0) {
        // data type
        double td = error;
        memcpy(gt.data, &td, sizeof(td));
    }

    // update error code
    double td = 0; // all good
    memcpy(gt.data, &td, sizeof(td));

    return 0;


}
