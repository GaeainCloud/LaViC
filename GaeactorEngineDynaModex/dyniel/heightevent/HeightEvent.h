#ifndef HeightEvent_H
#define HeightEvent_H

#include "HeightEventBase.h"
#include "HeightEvent_export_globals.h"

namespace hgtevt {

class HeightEvent_EXPORT HeightEvent
{
public:
    static HeightEventBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // HeightEvent_H
