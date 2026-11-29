#include "propagator_foo.h"

propagator_foo::propagator_foo(QObject *parent)
    : ppgt::PropagatorBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

propagator_foo::~propagator_foo()
{
}

ppgt::PropagatorBase *propagator_foo::create_plugin(QObject *parent)
{
    propagator_foo* t(new propagator_foo(parent));
    return t;
}

double propagator_foo::get_loss_in_dB(double distkm0)
{
    return 0.0;
}

