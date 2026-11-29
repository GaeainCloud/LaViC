#ifndef PROPAGATOR_H
#define PROPAGATOR_H

#include "PropagatorBase.h"
#include "propagator_export_globals.h"

namespace ppgt {

class PROPAGATOR_EXPORT Propagator
{
public:
    static PropagatorBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // PROPAGATOR_H
