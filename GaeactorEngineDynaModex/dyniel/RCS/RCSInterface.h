#ifndef RCSINTERFACE_H
#define RCSINTERFACE_H

#include "RCSBase.h"
#include "RCS_export_globals.h"

namespace rcsmdl {

class RCS_EXPORT RCSInterface {

public:

    virtual rcsmdl::RCSBase* create_plugin(QObject* parent) = 0;
    virtual ~RCSInterface() {}

};

}

Q_DECLARE_INTERFACE(rcsmdl::RCSInterface, "rcsmdl.RCS.interface")

#endif // RCSINTERFACE_H
