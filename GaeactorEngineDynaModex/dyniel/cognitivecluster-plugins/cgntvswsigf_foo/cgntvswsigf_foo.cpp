#include "cgntvswsigf_foo.h"

cgntvswsigf_foo::cgntvswsigf_foo(QObject *parent)
    : cgntv::CognitiveEMSigFeatureBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cgntvswsigf_foo::~cgntvswsigf_foo()
{
}

cgntv::CognitiveEMSigFeatureBase *cgntvswsigf_foo::create_plugin(QObject *parent)
{
    cgntvswsigf_foo* t(new cgntvswsigf_foo(parent));
    return t;
}

QString cgntvswsigf_foo::plugin_name()
{
    return native_plugin_name_;
}
