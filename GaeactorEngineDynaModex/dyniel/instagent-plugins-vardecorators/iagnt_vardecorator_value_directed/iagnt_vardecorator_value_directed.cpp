#include "iagnt_vardecorator_value_directed.h"

iagnt_vardecorator_value_directed::iagnt_vardecorator_value_directed(QObject *parent)
    : iagnt::VariableDecoratorBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_vardecorator_value_directed::~iagnt_vardecorator_value_directed()
{
}

iagnt::VariableDecoratorBase *iagnt_vardecorator_value_directed::create_plugin(QObject *parent)
{
    iagnt_vardecorator_value_directed* t(new iagnt_vardecorator_value_directed(parent));
    return t;
}

QJsonArray iagnt_vardecorator_value_directed::decorate(const QJsonArray &original,
                                                       const QJsonArray& extras)
{
    return original;
}



