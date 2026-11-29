#include "get_frame_int.h"
#include "GengineDefines.h"
#include <QString>
#include "kernel/KernelEnginePool.h"

#include <QObject>

double gng::get_frame_int::operator()(parameter_list_t parameters)
{
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 2) return 0;

    def_extract_integer;
    def_extract_qba;

    const auto param   = extract_qba(0);
    const auto dbgcode = extract_integer(1);

    if (dbgcode == -1) {
        std::cout << "Debugging Context" << std::endl;
    }

    const auto kep = aos::KernelEnginePool::instance();
    const auto engine = kep->engine_or_null(engine_name(mimo_context_id()));

    const auto& inframehex = gng::GengineFuncContext::frame_in_hex(mimo_context_id());
    if (inframehex.isEmpty()) {
        return 0;
    }

    static aos::ParamDataType t;
    auto value = engine->reparse(inframehex, param, t);

    qint64 i = 0;
    memcpy(&i, value.data(), value.size());
    return static_cast<double>(i);

}
