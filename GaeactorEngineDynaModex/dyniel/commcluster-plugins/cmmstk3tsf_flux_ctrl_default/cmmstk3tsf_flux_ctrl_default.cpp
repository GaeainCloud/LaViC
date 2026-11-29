#include "cmmstk3tsf_flux_ctrl_default.h"

cmmstk3tsf_flux_ctrl_default::cmmstk3tsf_flux_ctrl_default(QObject *parent)
    : cmmstk::CommStack3TransferBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk3tsf_flux_ctrl_default::~cmmstk3tsf_flux_ctrl_default()
{
}

void cmmstk3tsf_flux_ctrl_default::initialize()
{

}

cmmstk::CommStack3TransferBase *cmmstk3tsf_flux_ctrl_default::create_plugin(QObject *parent)
{
    cmmstk3tsf_flux_ctrl_default* t(new cmmstk3tsf_flux_ctrl_default(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk3tsf_flux_ctrl_default::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk3tsf_flux_ctrl_default::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk3tsf_flux_ctrl_default::plugin_name()
{
    return native_plugin_name_;
}
