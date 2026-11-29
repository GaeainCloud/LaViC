#include "iagnt_vardecorator_foo.h"

iagnt_vardecorator_foo::iagnt_vardecorator_foo(QObject *parent)
    : iagnt::VariableDecoratorBase(parent)
{
    this->loadConfigFromJson(this->native_plugin_name_);
}

iagnt_vardecorator_foo::~iagnt_vardecorator_foo()
{
}

iagnt::VariableDecoratorBase *iagnt_vardecorator_foo::create_plugin(QObject *parent)
{
    iagnt_vardecorator_foo* t(new iagnt_vardecorator_foo(parent));
    return t;
}

QJsonArray iagnt_vardecorator_foo::decorate(const QJsonArray &original,
                                            const QJsonArray& extras)
{
    return original;
}



