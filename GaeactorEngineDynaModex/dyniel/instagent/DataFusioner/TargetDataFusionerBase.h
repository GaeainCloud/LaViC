#ifndef TARGETDATAFUSIONERBASE_H
#define TARGETDATAFUSIONERBASE_H

#include <QObject>
#include "DataFusionerBase.h"

namespace iagnt {

class TargetDataFusionerBase : public DataFusionerBase
{
    Q_OBJECT
public:
    explicit TargetDataFusionerBase(QObject *parent = nullptr);

signals:

};


}



#endif // TARGETDATAFUSIONERBASE_H
