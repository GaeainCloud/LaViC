#ifndef PROPAGATORINTERFACE_H
#define PROPAGATORINTERFACE_H

#include "PropagatorBase.h"
#include "propagator_export_globals.h"

namespace ppgt {

class PROPAGATOR_EXPORT PropagatorInterface {

public:

    virtual ppgt::PropagatorBase* create_plugin(QObject* parent) = 0;
    virtual ~PropagatorInterface() {}

};

}

Q_DECLARE_INTERFACE(ppgt::PropagatorInterface, "ppgt.propagator.interface")

#endif // PROPAGATORINTERFACE_H
