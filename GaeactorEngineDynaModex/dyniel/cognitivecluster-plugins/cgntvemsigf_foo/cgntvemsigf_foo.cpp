#include "cgntvemsigf_foo.h"

cgntvemsigf_foo::cgntvemsigf_foo(QObject *parent)
    : cgntv::CognitiveEMSigFeatureBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cgntvemsigf_foo::~cgntvemsigf_foo()
{
}

cgntv::CognitiveEMSigFeatureBase *cgntvemsigf_foo::create_plugin(QObject *parent)
{
    cgntvemsigf_foo* t(new cgntvemsigf_foo(parent));
    return t;
}

QString cgntvemsigf_foo::plugin_name()
{
    return native_plugin_name_;
}
