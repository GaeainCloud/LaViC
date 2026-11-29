#include "scriptfunx_poi_var_get_number_by_location.h"
#include "ScriptDefines.h"
#include "PointOfInterest.h"
#include "InstagentVariable.h"
#include "InstagentVariablePoolwrtPOI.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_poi_var_get_number_by_location::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    def_sfx_extract_vector;
    const auto poikwd  = sfx_extract_qstring(0);
    const auto varname = sfx_extract_qstring(1);

    auto vectorok = false;
    const auto location = sfx_extract_vector(2, vectorok);

    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_poi_var_get_number" << std::endl;
    }

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto poi = agent->poi_or_null_by_keyword(poikwd);
    if (!poi) {
        double td = 2;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    // 设定参数
    QJsonArray extraloc;
    for (auto v : location) {
        extraloc.append(v);
    }

    double retval;
    bool bok = poi->varpool()->get_var_data(varname,retval,extraloc);
    if (!bok) {
        double td = 3;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }
    poi->varpool()->init_decorator(varname);

    if (!vectorok) {
        double td = 30;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    if (dbgcode == 2) {
        std::cout<<"scriptfunx_poi_var_get_number poikwd :"<<poikwd.toStdString()<<" varname "<<varname.toStdString()<<" varvalue "<<retval<<std::endl;
    }
    // update error code
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));



    return retval;

}
