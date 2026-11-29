#include "cgntvkg_foo.h"

cgntvkg_foo::cgntvkg_foo(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cgntvkg_foo::~cgntvkg_foo()
{
}

cgntv::CognitiveIFFBase *cgntvkg_foo::create_plugin(QObject *parent)
{
    cgntvkg_foo* t(new cgntvkg_foo(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntvkg_foo::assess_iff_result(const quint64 &agent_a_id,
                                                             const QString& target_fusion_id,
                                                             QStringList &evidences_in_support,
                                                             QStringList &evidences_against,
                                                             QStringList &assumptions)
{
    return cgntv::CognitiveIFF_UNKNOWN;
}

QString cgntvkg_foo::plugin_name()
{
    return native_plugin_name_;
}
