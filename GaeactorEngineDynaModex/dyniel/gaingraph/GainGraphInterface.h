#ifndef GainGraphINTERFACE_H
#define GainGraphINTERFACE_H

#include "GainGraphBase.h"
#include "GainGraph_export_globals.h"

namespace ggph {

class GainGraph_EXPORT GainGraphInterface {

public:

    virtual ggph::GainGraphBase* create_plugin(QObject* parent) = 0;
    virtual ~GainGraphInterface() {}

};

}

Q_DECLARE_INTERFACE(ggph::GainGraphInterface, "ggph.gaingraph.interface")

#endif // GainGraphINTERFACE_H
