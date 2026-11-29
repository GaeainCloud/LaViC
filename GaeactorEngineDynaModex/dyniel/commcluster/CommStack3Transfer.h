#ifndef CommStack3Transfer_H
#define CommStack3Transfer_H

#include "CommStack3TransferBase.h"
#include "commcluster_export_globals.h"

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStack3Transfer
{
public:
    static CommStack3TransferBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // CommStack3Transfer_H
