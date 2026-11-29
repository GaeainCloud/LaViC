#ifndef VARIABLEDECORATORFACTORY_H
#define VARIABLEDECORATORFACTORY_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class VariableDecoratorBase;
class INSTAGENT_EXPORT VariableDecoratorFactory : public QObject
{
    Q_OBJECT
public:
    explicit VariableDecoratorFactory(QObject *parent);

    static VariableDecoratorBase* build_vardecorator_or_null(const QString& plugin_full_name,
                                                             Instagent* agent,
                                                             QString bind_key,
                                                             QObject* parent);
};

}

#endif // VARIABLEDECORATORFACTORY_H
