#include "get_frame_5int_vec.h"
#include "GengineDefines.h"
#include <QString>
#include "kernel/KernelEnginePool.h"

#include <QObject>

double gng::get_frame_5int_vec::operator()(parameter_list_t parameters)
{
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 11) return 0;

    def_extract_integer;
    def_extract_qba;

    const auto param1   = extract_qba(0);
    const auto param2   = extract_qba(1);
    const auto param3   = extract_qba(2);
    const auto param4   = extract_qba(3);
    const auto param5   = extract_qba(4);

    const auto dbgcode = extract_integer(10);

    if (dbgcode == -1) {
        std::cout << "Debugging Context" << std::endl;
    }

    const auto kep = aos::KernelEnginePool::instance();
    const auto engine = kep->engine_or_null(engine_name(mimo_context_id()));

    const auto& inframehex = gng::GengineFuncContext::frame_in_hex(mimo_context_id());
    if (inframehex.isEmpty()) {
        return 0;
    }

    static QByteArrayList params;
    params.clear();
    params.append(param1);
    params.append(param2);
    params.append(param3);
    params.append(param4);
    params.append(param5);

    static QList<aos::ParamDataType> paramtypes;

    const auto values = engine->reparse(inframehex, params, paramtypes);

    static qint64 i = 0;
    static quint64 u = 0;
    static double td = 0.0;
    // return the value back
    for (auto j = 5; j < 10; ++j) {
        generic_type& gt = parameters[j];
        const auto& value = values[j - 5];
        const auto& type = paramtypes[j - 5];
        if (aos::ParamDataTypeHelper::is_signed_int_type(type)) {
            memmove(&i, value.data(), value.size());
            td = static_cast<double>(i);
            memcpy(gt.data, &td, sizeof(td));
        } else if (aos::ParamDataTypeHelper::is_unsigned_int_type(type)) {
            memmove(&u, value.data(), value.size());
            td = static_cast<double>(u);
            memcpy(gt.data, &td, sizeof(td));
        }
    }

    return 0;

}
