#ifndef FREQDISTINTERFACE_H
#define FREQDISTINTERFACE_H

#include "FreqDistBase.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FREQDIST_EXPORT FreqDistInterface {

public:

    virtual frqdst::FreqDistBase* create_plugin(QObject* parent) = 0;
    virtual ~FreqDistInterface() {}

};

}

Q_DECLARE_INTERFACE(frqdst::FreqDistInterface, "frqdst.freqdist.interface")

#endif // FREQDISTINTERFACE_H
