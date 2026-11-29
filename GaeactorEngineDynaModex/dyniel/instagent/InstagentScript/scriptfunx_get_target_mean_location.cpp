#include "scriptfunx_get_target_mean_location.h"
#include "InstagentVariablePool.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "redismanager.h"
#include "GaeaComm.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_target_mean_location::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;

    const auto targetidstr  = sfx_extract_qstring(0);
    const auto filterparam  = sfx_extract_qstring(1);
//    auto vectorok = false;
//    const auto location = sfx_extract_vector(2, vectorok);
    generic_type& rtlocation   = parameters[2];
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_target_mean_location" << std::endl;
    }

    auto agent = sfx_get_agent;
    if (rtlocation.type == generic_type::e_vector) {
        if (rtlocation.size == 5) {
            // get all locations of current target id

#ifdef USING_TRANS_BY_ECAL
            std::vector<double> location = gaeacomm::GaeaComm::getInstance().conn_channel().target_mean_location(agent->instagent_id(),
                                                                                           agent->iffcode().toStdString(),
                                                                                           targetidstr.toULongLong());
#else
            std::vector<double> location = gaeacomm::ConnectionGraph::target_mean_location(agent->instagent_id(),
                                                            agent->iffcode(),
                                                            targetidstr,
                                                            filterparam);
#endif
            memcpy(rtlocation.data, location.data(), 5 * sizeof(double));

        } else {
            // err return
            double td = 26;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
    } else {
        // err return
        double td = 25;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
