#include "CommStack1DataLinkBase.h"

namespace cmmstk {

CommStack1DataLinkBase::CommStack1DataLinkBase(QObject *parent)
    : CommStackPluginBase{parent}
    , q(new CircularQueue(128))
{
}




}


