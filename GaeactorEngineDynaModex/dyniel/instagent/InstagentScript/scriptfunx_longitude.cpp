#include "scriptfunx_longitude.h"
#include "ScriptDefines.h"
#include "Instagent.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_longitude::operator ()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 1) return 0;

    def_sfx_extract_integer;
    const auto dbgcode = sfx_extract_integer(0);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_longitude" << std::endl;
    }

    if (!agent || agent->lifespan_status() != iagnt::AgentLifeSpanWorking) {
        return 0;
    }

    double lon = 0.0;
    double lat = 0.0;
    double hgt = 0.0;
    int ref = 0;
    agent->position(lon, lat, hgt, ref);

    return lon;
}
