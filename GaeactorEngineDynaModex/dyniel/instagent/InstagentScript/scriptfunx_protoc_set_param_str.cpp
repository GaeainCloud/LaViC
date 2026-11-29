#include "scriptfunx_protoc_set_param_str.h"
#include "ScriptDefines.h"
#include "kernel/KernelEnginePool.h"
#include "ParamValuePack.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_protoc_set_param_str::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    generic_type& inframehetxtx= parameters[0];
    const auto inframehetxtx0= sfx_extract_qstring(0);
    const auto engine_name = sfx_extract_qstring(1);
    const auto params      = sfx_extract_qstring(2);
    const auto hexvalues   = sfx_extract_qstring(3);
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

    auto inframehex = QByteArray::fromHex(inframehetxtx0.toUtf8());
    if (inframehex.isEmpty()) {
        // err return
        double td = 7001;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    const auto kep = aos::KernelEnginePool::instance();
    const auto engine = kep->engine_or_null(engine_name);

    if (!engine) {
        double td = 7002;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    auto param_names = params.split(":");
    auto param_values = hexvalues.split(":");

    if (param_names.size() != param_values.size()) {
        double td = 7003;
        memcpy(errorgt.data, &td, sizeof(td));
        return td;
    }

    updates.clear();
    for (auto iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate) {
        const auto& param_name = param_names[iupdate];
        auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
        if (!pdef) {
            continue;
        }
        this->updates.insert(param_name.toUtf8(), param_values[iupdate].toUtf8());
    }

    aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
    inframehex = inframehex.toHex();
    memcpy(inframehetxtx.data, inframehex.data(), inframehex.size());

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return td;

}
