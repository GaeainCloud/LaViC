#ifndef CommStack4Application_H
#define CommStack4Application_H

#include "CommStack4ApplicationBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack4Application
{
public:
    static CommStack4ApplicationBase* get(const QString& plugin_name,
                                           QObject* parent = nullptr);


};

}




#endif // CommStack4Application_H
