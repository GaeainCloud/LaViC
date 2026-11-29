#include "scriptfunx_protoc_set_param_double.h"
#include "ScriptDefines.h"
#include "kernel/KernelEnginePool.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_protoc_set_param_double::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_number;
    def_sfx_extract_vector;
    generic_type& inframehetxtx= parameters[0];
    const auto inframehetxtx0= sfx_extract_qstring(0);
    const auto engine_name = sfx_extract_qstring(0);
    const auto params      = sfx_extract_qstring(1);
    const auto dvalues   = parameters[2];
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_protoc_get_param_bytes" << std::endl;
    }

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

    updates.clear();

    switch(dvalues.type) {
    case generic_type::e_scalar: {
        const auto& param_name = params;
        auto dvalue = sfx_extract_number(2);
        updates.insert(param_name.toUtf8(), aos::AosKernelCommon::double_to_bytearray(dvalue));
        aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
        break;
    }
    case generic_type::e_vector: {
        auto param_names = params.split(":");
        auto ok = false;
        auto param_values = sfx_extract_vector(3, ok);
        if (param_names.size() != param_values.size()) {
            double td = 7003;
            memcpy(errorgt.data, &td, sizeof(td));
            return td;
        }

        for (auto iupdate = 0, nupdates = param_names.size(); iupdate < nupdates; ++iupdate) {
            const auto& param_name = param_names[iupdate];
            auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
            if (!pdef) {
                continue;
            }
            switch(pdef->type()) {
            default:
            case aos::ParamDataDOUBLE64: {
                this->updates.insert(param_name.toUtf8(), aos::AosKernelCommon::double_to_bytearray(param_values[iupdate]));
                break;
            }
            case aos::ParamDataFLOAT32: {
                this->updates.insert(param_name.toUtf8(), aos::AosKernelCommon::float_to_bytearray(param_values[iupdate]));
                break;
            }
            }
        }

        aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
        break;
    }
    }

    inframehex = inframehex.toHex();
    memcpy(inframehetxtx.data, inframehex.data(), inframehex.size());

    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return td;
}
