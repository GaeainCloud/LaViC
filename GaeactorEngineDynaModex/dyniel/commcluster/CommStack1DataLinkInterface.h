#ifndef COMMSTACK1DATALINKINTERFACE_H
#define COMMSTACK1DATALINKINTERFACE_H

#include "CommStack1DataLinkBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack1DataLinkInterface {

public:
    
    virtual cmmstk::CommStack1DataLinkBase* create_plugin(QObject* parent) = 0;
    virtual ~CommStack1DataLinkInterface() {}

};

}

Q_DECLARE_INTERFACE(cmmstk::CommStack1DataLinkInterface, "cmmstk.commstack1datalink.interface")

#endif // COMMSTACK1DATALINKINTERFACE_H
