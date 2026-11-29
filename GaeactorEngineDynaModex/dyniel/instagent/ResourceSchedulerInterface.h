#ifndef RESOURCESCHEDULERINTERFACE_H
#define RESOURCESCHEDULERINTERFACE_H

#include "ResourceSchedulerBase.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT ResourceSchedulerInterface {

public:

    virtual iagnt::ResourceSchedulerBase* create_plugin(QObject* parent) = 0;
    virtual ~ResourceSchedulerInterface() {}

};

}

Q_DECLARE_INTERFACE(iagnt::ResourceSchedulerInterface, "iagnt.resourcescheduler.interface")

#endif // RESOURCESCHEDULERINTERFACE_H
