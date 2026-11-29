#ifndef COMMSTACK1DATALINK_H
#define COMMSTACK1DATALINK_H

#include "CommStack1DataLinkBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack1DataLink
{
public:
    static CommStack1DataLinkBase* get(const QString& plugin_name,
                                       QObject* parent = nullptr);


};

}




#endif // COMMSTACK1DATALINK_H
