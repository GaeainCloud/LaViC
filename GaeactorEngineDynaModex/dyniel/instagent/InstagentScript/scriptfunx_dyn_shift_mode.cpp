#include "scriptfunx_dyn_shift_mode.h"
#include "ScriptDefines.h"
#include "DynamicsBase.h"
#include "easy/profiler.h"
#include <QJsonDocument>

double iagnt::scriptfunx_dyn_shift_mode::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_qstring;
    def_sfx_extract_integer;
    const auto tgtdynname   = sfx_extract_qstring(0);
    const auto tgtdynmode   = sfx_extract_integer(1);
    const auto tgtdynparam   = sfx_extract_qstring(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode      = sfx_extract_integer(4);

    auto agent = sfx_get_agent;

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto tft_dyn = agent->dynamics_or_null(tgtdynname);
    if (nullptr == tft_dyn)
    {
        // bad dynamics shift
        double td = 9;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    if (dbgcode == 2)
    {
        std::cout << "Debugging Context: scriptfunx_dyn_shift_mode" <<tgtdynname.toStdString() <<" "
                  << tgtdynmode<<" \n";
    }

    if (tgtdynparam.isEmpty()) {
        bool bret = tft_dyn->shift_mode(tgtdynmode);
        if (!bret)
        {
            // shift mode failed
            double td = 9;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        } else {
            // shift mode success
            double td = 0;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
    } else {
        QStringList param_values = tgtdynparam.split(":");
        QJsonArray params;
        if (!param_values.isEmpty())
        {
            // params.resize(param_values.size());
            for(int j = 0; j < param_values.size();j++)
            {
                params.append(param_values.at(j).toDouble());
            }
        }
        // check tgtdynparam is a json string
        if (params.size() == 0)
        {
            // bad json string
            double td = 27;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        } else {
            QJsonObject paramobj;
            paramobj.insert("params", params);
            bool bret = tft_dyn->prepare_and_shift_mode(tgtdynmode, paramobj);
            if (!bret)
            {
                // shift mode failed
                double td = 9;
                memcpy(errorgt.data, &td, sizeof(td));
                return 0;
            }
        }
    }

    // shift mode success
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
