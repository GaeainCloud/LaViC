#include "set_frame_by_hex.h"
#include "GengineDefines.h"
#include <QString>
#include "kernel/KernelEnginePool.h"

#include <QObject>

double gng::set_frame_by_hex::operator()(parameter_list_t parameters)
{
    typedef typename exprtk::igeneric_function<double>::generic_type generic_type;
    typedef typename generic_type::string_view string_t;
    typedef typename generic_type::scalar_view scalar_t;

    if (parameters.size() < 1) return 0;

    def_extract_integer;
    def_extract_qba;

    const auto inframe = extract_qba(0);
    const auto dbgcode = extract_integer(1);

    if (dbgcode == -1) {
        std::cout << "Debugging Context" << std::endl;
    }

    gng::GengineFuncContext::update_frame_in_hex(mimo_context_id(), QByteArray::fromHex(inframe));
    return 0;
}
