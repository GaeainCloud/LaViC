#include "scriptfunx_poi_get_space_occupy_agent.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"
#include "loghelper.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_poi_get_space_occupy_agent::operator()(std::string& result,parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    result.clear();
    if (parameters.size() < 3)
    {
        double td = 1;
        return td;
    }

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto poikwd   = sfx_extract_qstring(0);
    generic_type& errorgt   = parameters[1];
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;


    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    auto poi = agent->poi_or_null_by_keyword(poikwd);
    if (!poi) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    auto keylist = poi->poiKey().split("_");
    iagnt::AgentIdType occupy_agent_id = 0;
    QString occupy_agent_id_str;
    if(keylist.size() == 2)
    {
        uint64_t poiid = keylist.at(1).toULongLong();
        occupy_agent_id = agent->get_event_occupy_agent_id(poiid);

        //result = std::to_string(occupy_agent_id);
        occupy_agent_id_str = QString::number(occupy_agent_id);
        result = occupy_agent_id_str.toStdString();
    }


    if (dbgcode == 2)
    {
        std::cout<<" scriptfunx_poi_get_space_occupy_agent "<<agent->instagent_id()<<" poikey "<<poi->poiKey().toStdString()<<" poikwd "<<poikwd.toStdString()<<" occupy_agent "<<occupy_agent_id<<" "<<occupy_agent_id_str.toStdString()<<" "<<result<<"\n";
    }

    if (result.empty() || occupy_agent_id == 0) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    else
    {
        double td = 0;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }
    return !(result.empty() || occupy_agent_id == 0)  ? 1 : 0;
}
