#include "scriptfunx_dyn_feat.h"
#include "DynamicsBase.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"
#include "InstagentWaypointPack.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_dyn_feat::operator()(std::string& result,
                                              parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto featpath = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_schedule_take_resource" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto paths = featpath.split(".");
    if (paths.isEmpty()) {
        double td = 13;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto cur_dyn = agent->current_dynamics_or_null();
    if (!cur_dyn) {
        // bad dynamics shift
        double td = 9;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto current_wpk = cur_dyn->current_wpk();
    if (!current_wpk) {
        // bad dynamics shift
        double td = 15;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }



    switch(paths.size()) {
    case 2: {
        if (paths.at(0) == "curWps"
            && paths.at(1) == "wpsPathPlanner") {
            // "curWps.wpsPathPlanner"
            result = current_wpk->wpsPathPlanner().toStdString();
        }
        break;
    }
    case 3: {
        if (paths.at(0) == "curWps"
            && paths.at(1) == "wpsGenPOIs"
            && paths.at(2) == "first") {
            // "curWps.wpsGenPOIs.first"
            auto pois = current_wpk->wpsGenPois();
            if (pois.isEmpty()) {
                result = "";
            } else {
                result = pois.first().toStdString();
            }
        } else if (paths.at(0) == "curWps"
                   && paths.at(1) == "wpsGenPOIs"
                   && paths.at(2) == "last") {
            // "curWps.wpsGenPOIs.last"
            auto pois = current_wpk->wpsGenPois();
            if (pois.isEmpty()) {
                result = "";
            } else {
                result = pois.last().toStdString();
            }
        }
        break;
    }
    default: {
        // path not found
        double td = 14;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    }

    if (paths[0] == "curWps") {

    } else {


    }


    return agent->missionable() ? 1 : 0;

}
