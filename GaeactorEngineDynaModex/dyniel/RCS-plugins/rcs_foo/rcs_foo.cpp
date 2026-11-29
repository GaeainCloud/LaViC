#include "rcs_foo.h"

rcs_foo::rcs_foo(QObject *parent)
    : rcsmdl::RCSBase(parent)
{
    load_config_from_json(this->native_plugin_name_);
}

rcs_foo::~rcs_foo()
{
}

rcsmdl::RCSBase *rcs_foo::create_plugin(QObject *parent)
{
    rcs_foo* t(new rcs_foo(parent));
    return t;
}

double rcs_foo::get_rcs_simple() {

    return 1.0;
}

