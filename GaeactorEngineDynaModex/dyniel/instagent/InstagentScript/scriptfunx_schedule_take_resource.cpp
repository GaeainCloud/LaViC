#include "scriptfunx_schedule_take_resource.h"
#include "ScriptDefines.h"
#include "ResourceSchedulerBase.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_schedule_take_resource::operator()(std::string& result,
                                                            parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto rschkwd = sfx_extract_qstring(0);
    const auto agentId = sfx_extract_qstring(1);
    generic_type& rscType   = parameters[2];
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_schedule_take_resource" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    if (rschkwd.trimmed().isEmpty()) {
        double td = 10;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto rSchdlr = agent->rscheduler_or_null(rschkwd);
    if (!rSchdlr) {
        double td = 11;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    gaeacomm::COMM_RESOURCE_TYPE tRscType = gaeacomm::RESOURCE_TYPE_UNDEFINE;
    auto error = 0;
    auto rscKey = rSchdlr->take_resource(agentId, tRscType, error);

    if (error != 0) {
        // data type
        double td = error;
        memcpy(errorgt.data, &td, sizeof(td));
    }

    if (rscKey.trimmed().isEmpty()) {
        // update error code
        double td = 12; // bad rsc key
        memcpy(errorgt.data, &td, sizeof(td));
    }

    // data type
    double val = -1.0f;
    switch (tRscType) {
    case gaeacomm::RESOURCE_TYPE_UNDEFINE:val = -1.0f;break;
    case gaeacomm::RESOURCE_TYPE_SUBAGENT:val = 0.0f;break;
    case gaeacomm::RESOURCE_TYPE_VARIABLE:val = 1.0f;break;
    case gaeacomm::RESOURCE_TYPE_FLDMDSMD:val = 2.0f;break;
    case gaeacomm::RESOURCE_TYPE___POI___:val = 3.0f;break;
    case gaeacomm::RESOURCE_TYPE_WAYPATH_:val = 4.0f;break;
    default:
        break;
    }

    memcpy(rscType.data, &val, sizeof(val));
    //memcpy(rscType.data, &tRscType, sizeof(tRscType));


    result.clear();
    result = rscKey.toStdString();

    if (result.size() == 0) {
        // update error code
        double td = 12; // bad rsc key result
        memcpy(errorgt.data, &td, sizeof(td));
    }

    // update error code
    double td = 0; // all good
    memcpy(errorgt.data, &td, sizeof(td));
    if (dbgcode == 2) {
        std::cout<<"scriptfunx_schedule_take_resource rschkwd: "<<rschkwd.toStdString()<<" "<<agentId.toStdString()<<" wps result "<<result<<std::endl;
    }
    return 0;

}
