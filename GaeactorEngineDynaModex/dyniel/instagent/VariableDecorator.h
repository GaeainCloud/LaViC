#ifndef VARIABLEDECORATOR_H
#define VARIABLEDECORATOR_H

#include "VariableDecoratorBase.h"
#include "Instagent.h"
#include "instagent_export_globals.h"

namespace iagnt {
class INSTAGENT_EXPORT VariableDecorator
{
public:
    static VariableDecoratorBase* get(const QString& plugin_name, QObject* parent);
};
}

#endif // VARIABLEDECORATOR_H
