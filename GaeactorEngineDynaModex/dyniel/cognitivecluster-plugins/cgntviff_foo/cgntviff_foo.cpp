#include "cgntviff_foo.h"

cgntviff_foo::cgntviff_foo(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
    load_evidences();
}

cgntviff_foo::~cgntviff_foo()
{
}

cgntv::CognitiveIFFBase *cgntviff_foo::create_plugin(QObject *parent)
{
    cgntviff_foo* t(new cgntviff_foo(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntviff_foo::assess_iff_result(const quint64 &agent_a_id,
                                                              const QString& target_fusion_id,
                                                              QStringList &evidences_in_support,
                                                              QStringList &evidences_against,
                                                              QStringList &assumptions)
{
    return cgntv::CognitiveIFF_UNKNOWN;
}

QString cgntviff_foo::plugin_name()
{
    return native_plugin_name_;
}
