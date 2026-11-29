#ifndef CommStack3TransferINTERFACE_H
#define CommStack3TransferINTERFACE_H

#include "CommStack3TransferBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack3TransferInterface {

public:
    
    virtual cmmstk::CommStack3TransferBase* create_plugin(QObject* parent) = 0;
    virtual ~CommStack3TransferInterface() {}

};

}

Q_DECLARE_INTERFACE(cmmstk::CommStack3TransferInterface, "cmmstk.commstack3transfer.interface")

#endif // CommStack3TransferINTERFACE_H
