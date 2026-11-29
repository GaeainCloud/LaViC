#include "cmmstk2nwk_foo.h"

cmmstk2nwk_foo::cmmstk2nwk_foo(QObject *parent)
    : cmmstk::CommStack2NetworkBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk2nwk_foo::~cmmstk2nwk_foo()
{
}

void cmmstk2nwk_foo::initialize()
{

}

cmmstk::CommStack2NetworkBase *cmmstk2nwk_foo::create_plugin(QObject *parent)
{
    cmmstk2nwk_foo* t(new cmmstk2nwk_foo(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk2nwk_foo::process_app2datalink(cmmstk::CommStackFrameElement *fe,
                                                               cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk2nwk_foo::process_datalink2app(cmmstk::CommStackFrameElement *fe,
                                                               cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk2nwk_foo::plugin_name()
{
    return native_plugin_name_;
}

