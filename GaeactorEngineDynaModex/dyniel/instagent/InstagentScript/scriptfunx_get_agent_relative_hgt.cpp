#include "scriptfunx_get_agent_relative_hgt.h"
#include "ScriptDefines.h"
#include "Instagent.h"
#include "InstagentPool.h"
#include "InstagentCommon.h"

#include "DemserviceStandalone.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_get_agent_relative_hgt::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto dbgcode = sfx_extract_integer(1);

    Instagent * agent = nullptr;
    if(agentidstr.isEmpty())
    {
        agent = sfx_get_agent;
    }
    else
    {
        agent = iagnt::InstagentPool::instance()->instagnt_or_null(agentidstr.toULongLong());
    }

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_get_agent_relative_hgt" << std::endl;
    }

    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        return 0;
    }

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    agent->position(lon, lat, hgt, ref);
    //std::cout<<"get +++ hgt :"<<lon<<" "<<lat<<" "<<" "<<hgt<<" ref "<<ref<<std::endl;
    double rethgt = 0.0;
    switch (ref) {
    case 0: {

        if(!this->demservice_standalone)
        {
            auto& ds = DemserviceStandalone::getInstance();
            ds.initializeElevationPath(QString("%1/Gaeactor/DEM/HGT").arg(iagnt::InstagentCommon::get_home_dir()));
            this->demservice_standalone = &ds;
        }
        if (demservice_standalone) {
            auto demhgt = demservice_standalone->getElevation(lon, lat);
            rethgt = hgt - demhgt;
        } else {
            rethgt = 0.0;
        }

        break;
    }
    case 1: {
//        std::cout<<"get hgt:"<<hgt<<std::endl;
        rethgt = hgt;
        break;
    }
    default: {
        rethgt = 0;
        break;
    }
    }
    if (dbgcode == 2) {
        std::cout << "scriptfunx_get_agent_relative_hgt hgt " <<rethgt<< std::endl;
    }
    return rethgt;

}
