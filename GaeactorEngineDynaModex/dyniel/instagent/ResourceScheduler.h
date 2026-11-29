#ifndef RESOURCESCHEDULER_H
#define RESOURCESCHEDULER_H


#include "ResourceSchedulerBase.h"
#include "Instagent.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT ResourceScheduler
{
public:
    static ResourceSchedulerBase* get(const QString& plugin_name, QObject* parent);
};

}



#endif // RESOURCESCHEDULER_H
