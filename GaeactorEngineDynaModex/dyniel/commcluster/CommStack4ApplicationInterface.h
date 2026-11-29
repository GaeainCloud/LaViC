#ifndef CommStack4ApplicationINTERFACE_H
#define CommStack4ApplicationINTERFACE_H

#include "CommStack4ApplicationBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack4ApplicationInterface {

public:
    
    virtual cmmstk::CommStack4ApplicationBase* create_plugin(QObject* parent) = 0;
    virtual ~CommStack4ApplicationInterface() {}

};

}

Q_DECLARE_INTERFACE(cmmstk::CommStack4ApplicationInterface, "cmmstk.CommStack4Application.interface")

#endif // CommStack4ApplicationINTERFACE_H
