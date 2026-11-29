#ifndef CommStack2Network_H
#define CommStack2Network_H

#include "CommStack2NetworkBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack2Network
{
public:
    static CommStack2NetworkBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // CommStack2Network_H
