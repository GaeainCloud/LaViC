#include "scriptfunx_ib_register_aab.h"
#include "ScriptDefines.h"
#include "ConnectionGraph.h"
#include "GaeaComm.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_ib_register_aab::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 2) return 0;

    def_sfx_extract_integer;
    generic_type& errorgt   = parameters[0];
    const auto dbgcode = sfx_extract_integer(1);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_ib_register_aab" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // get AaB parameters
    auto& conngraph = gaeacomm::GaeaComm::getInstance().conn_graph();
    // calling updateSensingGraph
//    conngraph.updateSensingGraph();

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
