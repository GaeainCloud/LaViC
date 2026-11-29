#ifndef DYNAMICS_H
#define DYNAMICS_H

#include "DynamicsBase.h"
#include "Instagent.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT Dynamics
{
public:
    static DynamicsBase* get(const QString& plugin_name, QObject* parent = nullptr);
};

}


#endif // DYNAMICS_H
