#include "cgntviff_rcrt.h"

cgntviff_rcrt::cgntviff_rcrt(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
    load_evidences();
}

cgntviff_rcrt::~cgntviff_rcrt()
{
}

cgntv::CognitiveIFFBase *cgntviff_rcrt::create_plugin(QObject *parent)
{
    cgntviff_rcrt* t(new cgntviff_rcrt(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntviff_rcrt::assess_iff_result(const quint64 &agent_a_id,
                                                               const QString& target_fusion_id,
                                                               QStringList &evidences_in_support,
                                                              QStringList &evidences_against,
                                                              QStringList &assumptions)
{
    return cgntv::CognitiveIFF_UNKNOWN;
}

QString cgntviff_rcrt::plugin_name()
{
    return native_plugin_name_;
}
