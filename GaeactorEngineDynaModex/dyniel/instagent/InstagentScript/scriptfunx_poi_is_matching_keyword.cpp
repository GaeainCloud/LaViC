#include "scriptfunx_poi_is_matching_keyword.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_poi_is_matching_keyword::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    if (parameters.size() < 3) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto poikey = sfx_extract_qstring(0);
    const auto poikwd = sfx_extract_qstring(1);
    const auto dbgcode = sfx_extract_integer(2);

    auto agent = sfx_get_agent;


    if (!agent) {
        return 0;
    }

    auto poi = agent->poi_or_null_by_keyword(poikwd);
    if (!poi) {
        return 0;
    }

    if (dbgcode == 2) {
        double result = poi->poiKey() == poikey ? 1 : 0;
        std::cout<<"scriptfunx_poi_is_matching_keyword poikey :"<<poikey.toStdString()<<" poikwd "<<poikwd.toStdString()<<" "<<poi->poiKey().toStdString()<<" result "<<result<<"\n";
    }

    return poi->poiKey() == poikey ? 1 : 0;

}
