#include "scriptfunx_dbl2strex.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_dbl2strex::operator()(std::string& result, parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)
    result.clear();

    scalar_t s(parameters[0]);
    auto dbl = s.v_;

    scalar_t p(parameters[1]);
    auto precision = p.v_;

    //        result += std::to_string(dbl);

    QString qstring = QString::number(dbl, 'f', static_cast<int>(precision));
    result += qstring.toStdString();

    return double(0);
}
