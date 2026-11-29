#ifndef VARIABLEDECORATORINTERFACE_H
#define VARIABLEDECORATORINTERFACE_H

#include "VariableDecoratorBase.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT VariableDecoratorInterface {

public:

    virtual iagnt::VariableDecoratorBase* create_plugin(QObject* parent) = 0;
    virtual ~VariableDecoratorInterface() {}

};

}

Q_DECLARE_INTERFACE(iagnt::VariableDecoratorInterface, "iagnt.vardecorator.interface")


#endif // VARIABLEDECORATORINTERFACE_H
