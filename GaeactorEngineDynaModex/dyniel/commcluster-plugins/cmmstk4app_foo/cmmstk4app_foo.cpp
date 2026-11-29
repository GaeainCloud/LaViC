#include "cmmstk4app_foo.h"

cmmstk4app_foo::cmmstk4app_foo(QObject *parent)
    : cmmstk::CommStack4ApplicationBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk4app_foo::~cmmstk4app_foo()
{
}

void cmmstk4app_foo::initialize()
{

}

cmmstk::CommStack4ApplicationBase *cmmstk4app_foo::create_plugin(QObject *parent)
{
    cmmstk4app_foo* t(new cmmstk4app_foo(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk4app_foo::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk4app_foo::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk4app_foo::plugin_name()
{
    return native_plugin_name_;
}
