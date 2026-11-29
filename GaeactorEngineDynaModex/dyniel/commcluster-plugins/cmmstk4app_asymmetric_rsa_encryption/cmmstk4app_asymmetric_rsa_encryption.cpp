#include "cmmstk4app_asymmetric_rsa_encryption.h"

cmmstk4app_asymmetric_rsa_encryption::cmmstk4app_asymmetric_rsa_encryption(QObject *parent)
    : cmmstk::CommStack4ApplicationBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk4app_asymmetric_rsa_encryption::~cmmstk4app_asymmetric_rsa_encryption()
{
}

void cmmstk4app_asymmetric_rsa_encryption::initialize()
{

}

cmmstk::CommStack4ApplicationBase *cmmstk4app_asymmetric_rsa_encryption::create_plugin(QObject *parent)
{
    cmmstk4app_asymmetric_rsa_encryption* t(new cmmstk4app_asymmetric_rsa_encryption(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk4app_asymmetric_rsa_encryption::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

cmmstk::CommStackEventType cmmstk4app_asymmetric_rsa_encryption::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    return cmmstk::CommStackUndefinedError;
}

QString cmmstk4app_asymmetric_rsa_encryption::plugin_name()
{
    return native_plugin_name_;
}
