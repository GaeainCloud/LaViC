#include "scriptfunx_protoc_set_param_int.h"
#include "ScriptDefines.h"
#include "kernel/KernelEnginePool.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_protoc_set_param_int::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 6) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    def_sfx_extract_vector;
    generic_type& inframehetxtx= parameters[0];
    const auto inframehetxtx0= sfx_extract_qstring(0);
    const auto engine_name = sfx_extract_qstring(1);
    const auto params      = sfx_extract_qstring(2);
    const auto dvalues   = parameters[3];
    generic_type& errorgt   = parameters[4];
    const auto dbgcode = sfx_extract_integer(5);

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


    QMap<QByteArray, QByteArray> updates;

    switch(dvalues.type) {
    case generic_type::e_scalar: {
        const auto& param_name = params;
        auto pdef = engine->param_def_one_or_null(param_name.toUtf8());
        if (!pdef) {
            break;
        }
        switch(pdef->type()) {
        default:
        case aos::ParamDataUINT8:
        case aos::ParamDataUINT16:
        case aos::ParamDataULONG32:
        {
            updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint_to_bytearray(sfx_extract_integer(2), pdef->width()));
            break;
        }
        case aos::ParamDataULONGLONG64:
        {
            updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint64_to_bytearray(sfx_extract_integer(2), pdef->width()));
            break;
        }
        case aos::ParamDataINT8:
        case aos::ParamDataINT16:
        case aos::ParamDataLONG32:
        {
            updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int_to_bytearray(sfx_extract_integer(2), pdef->width()));
            break;
        }
        case aos::ParamDataLONGLONG64:
        {
            updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int64_to_bytearray(sfx_extract_integer(2), pdef->width()));
            break;
        }
        }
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
            case aos::ParamDataUINT8:
            case aos::ParamDataUINT16:
            case aos::ParamDataULONG32:
            {
                updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint_to_bytearray(param_values[iupdate], pdef->width()));
                break;
            }
            case aos::ParamDataULONGLONG64:
            {
                updates.insert(param_name.toUtf8(), aos::AosKernelCommon::uint64_to_bytearray(param_values[iupdate], pdef->width()));
                break;
            }
            case aos::ParamDataINT8:
            case aos::ParamDataINT16:
            case aos::ParamDataLONG32:
            {
                updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int_to_bytearray(param_values[iupdate], pdef->width()));
                break;
            }
            case aos::ParamDataLONGLONG64:
            {
                updates.insert(param_name.toUtf8(), aos::AosKernelCommon::int64_to_bytearray(param_values[iupdate], pdef->width()));
                break;
            }
            }
        }

        aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);
        break;
    }
    case exprtk::type_store<double>::e_unknown:
    case exprtk::type_store<double>::e_string:
        break;
    }

    inframehex = inframehex.toHex();
    memcpy(inframehetxtx.data, inframehex.data(), inframehex.size());

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));
    return 0;

}
