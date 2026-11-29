#include "cmmstk3tsf_foo.h"

cmmstk3tsf_foo::cmmstk3tsf_foo(QObject *parent)
    : cmmstk::CommStack3TransferBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk3tsf_foo::~cmmstk3tsf_foo()
{
}

void cmmstk3tsf_foo::initialize()
{

}

cmmstk::CommStack3TransferBase *cmmstk3tsf_foo::create_plugin(QObject *parent)
{
    cmmstk3tsf_foo* t(new cmmstk3tsf_foo(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk3tsf_foo::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk3tsf_foo::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk3tsf_foo::plugin_name()
{
    return native_plugin_name_;
}
