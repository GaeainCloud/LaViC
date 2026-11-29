#ifndef GainGraph_H
#define GainGraph_H

#include "GainGraphBase.h"
#include "GainGraph_export_globals.h"

namespace ggph {

class GainGraph_EXPORT GainGraph
{
public:
    static GainGraphBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // GainGraph_H
