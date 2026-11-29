#ifndef HeightEventINTERFACE_H
#define HeightEventINTERFACE_H

#include "HeightEventBase.h"
#include "HeightEvent_export_globals.h"

namespace hgtevt {

class HeightEvent_EXPORT HeightEventInterface {

public:

    virtual hgtevt::HeightEventBase* create_plugin(QObject* parent) = 0;
    virtual ~HeightEventInterface() {}

};

}

Q_DECLARE_INTERFACE(hgtevt::HeightEventInterface, "hgtevt.heightevent.interface")

#endif // HeightEventINTERFACE_H
