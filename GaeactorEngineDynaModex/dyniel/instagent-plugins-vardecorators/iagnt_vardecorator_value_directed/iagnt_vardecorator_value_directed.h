#ifndef iagnt_vardecorator_value_directed_H
#define iagnt_vardecorator_value_directed_H


#include "VariableDecoratorPlugins.h"

namespace iagnt {
class Instagent;
}

class iagnt_vardecorator_value_directed
    : public iagnt::VariableDecoratorBase
    , public iagnt::VariableDecoratorInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_vardecorator_value_directed.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::VariableDecoratorInterface)

public:
    iagnt_vardecorator_value_directed(QObject* parent = nullptr);
    virtual ~iagnt_vardecorator_value_directed();

    iagnt::VariableDecoratorBase* create_plugin(QObject* parent = nullptr) override;

    virtual QJsonArray decorate(const QJsonArray& original,
                                const QJsonArray& extras) override;

private:

    const QString native_plugin_name_ = "iagnt_vardecorator_value_directed";


};





#endif // iagnt_vardecorator_value_directed_H
