#ifndef DYNAMICSINTERFACE_H
#define DYNAMICSINTERFACE_H

#include "DynamicsBase.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT DynamicsInterface {

public:

    virtual iagnt::DynamicsBase* create_plugin(QObject* parent) = 0;
    virtual ~DynamicsInterface() {}

};

}

Q_DECLARE_INTERFACE(iagnt::DynamicsInterface, "iagnt.dynamics.interface")

#endif // DYNAMICSINTERFACE_H
