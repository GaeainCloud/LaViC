#ifndef CommStack2NetworkINTERFACE_H
#define CommStack2NetworkINTERFACE_H

#include "CommStack2NetworkBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack2NetworkInterface {

public:
    
    virtual cmmstk::CommStack2NetworkBase* create_plugin(QObject* parent) = 0;
    virtual ~CommStack2NetworkInterface() {}

};

}

Q_DECLARE_INTERFACE(cmmstk::CommStack2NetworkInterface, "cmmstk.commstack2network.interface")

#endif // CommStack2NetworkINTERFACE_H
