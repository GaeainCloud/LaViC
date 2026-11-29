#include "set_frame_int32.h"
#include "GengineDefines.h"
#include <QString>
#include "kernel/KernelEnginePool.h"
#include "ParamValuePack.h"
#include "ParameterDef.h"

#include <QObject>

double gng::set_frame_int32::operator()(parameter_list_t parameters)
{
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 3) return 0;

    def_extract_integer;
    def_extract_qba;

    const auto param = extract_qba(0);
    const auto value = extract_integer(1);
    const auto dbgcode = extract_integer(2);

    if (dbgcode == -1) {
        std::cout << "Debugging Context" << std::endl;
    }

    const auto kep = aos::KernelEnginePool::instance();
    const auto engine = kep->engine_or_null(engine_name(mimo_context_id()));

    auto pdef = engine->param_def_one_or_null(param);
    if (!pdef) {
        return 0;
    }

    auto& inframehex = gng::GengineFuncContext::frame_in_hex(mimo_context_id());
    if (inframehex.isEmpty()) {
        return 0;
    }

    static QMap<QByteArray, QByteArray> updates;
    updates.clear();
    updates.insert(param, aos::AosKernelCommon::int_to_bytearray(value, pdef->width()));

    aos::ParamValuePack::post_process(inframehex, engine, updates, inframehex);

    return 0;
}
