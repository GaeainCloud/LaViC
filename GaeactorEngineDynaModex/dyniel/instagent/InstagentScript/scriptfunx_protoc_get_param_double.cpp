#include "scriptfunx_protoc_get_param_double.h"
#include "ScriptDefines.h"
#include "kernel/KernelEnginePool.h"


#include "easy/profiler.h"

double iagnt::scriptfunx_protoc_get_param_double::operator()(parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 5) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto inframehetxtx= sfx_extract_qstring(0);
    const auto engine_name  = sfx_extract_qstring(1);
    const auto param_name   = sfx_extract_qstring(2);
    generic_type& errorgt   = parameters[3];
    const auto dbgcode = sfx_extract_integer(4);

    if (dbgcode == -1) {
        std::cout << "Debugging Context: scriptfunx_protoc_get_param_double" << std::endl;
    }

    const auto inframehex = QByteArray::fromHex(inframehetxtx.toUtf8());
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

    aos::ParamDataType t;
    const auto value = engine->reparse(inframehex, param_name.toUtf8(), t);
    switch (t) {
    case aos::ParamDataFLOAT32: {
        float f = 0;
        memcpy(&f, value.data(), value.size());
        return static_cast<double>(f);
    }
    case aos::ParamDataDOUBLE64: {
        double d = 0;
        memcpy(&d, value.data(), value.size());
        return static_cast<double>(d);
    }
    default :{
        double d = 0;
        memcpy(&d, value.data(), value.size());
        return static_cast<double>(d);
    }
    }

}
