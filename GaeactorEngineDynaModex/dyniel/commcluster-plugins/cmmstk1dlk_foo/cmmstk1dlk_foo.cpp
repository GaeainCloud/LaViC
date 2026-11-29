#include "cmmstk1dlk_foo.h"

cmmstk1dlk_foo::cmmstk1dlk_foo(QObject *parent)
    : cmmstk::CommStack1DataLinkBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk1dlk_foo::~cmmstk1dlk_foo()
{
}

void cmmstk1dlk_foo::initialize()
{

}


cmmstk::CommStack1DataLinkBase *cmmstk1dlk_foo::create_plugin(QObject *parent)
{
    cmmstk1dlk_foo* t(new cmmstk1dlk_foo(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk1dlk_foo::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk1dlk_foo::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk1dlk_foo::plugin_name()
{
    return native_plugin_name_;
}

