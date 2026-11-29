#include "cmmstk2nwk_global_static_routing_default.h"

cmmstk2nwk_global_static_routing_default::cmmstk2nwk_global_static_routing_default(QObject *parent)
    : cmmstk::CommStack2NetworkBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk2nwk_global_static_routing_default::~cmmstk2nwk_global_static_routing_default()
{
}

void cmmstk2nwk_global_static_routing_default::initialize()
{

}

cmmstk::CommStack2NetworkBase *cmmstk2nwk_global_static_routing_default::create_plugin(QObject *parent)
{
    cmmstk2nwk_global_static_routing_default* t(new cmmstk2nwk_global_static_routing_default(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk2nwk_global_static_routing_default::process_app2datalink(cmmstk::CommStackFrameElement *fe,
                                                               cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk2nwk_global_static_routing_default::process_datalink2app(cmmstk::CommStackFrameElement *fe,
                                                               cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk2nwk_global_static_routing_default::plugin_name()
{
    return native_plugin_name_;
}

