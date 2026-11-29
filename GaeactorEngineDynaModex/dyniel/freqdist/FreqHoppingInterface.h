#ifndef FREQHOPPINGINTERFACE_H
#define FREQHOPPINGINTERFACE_H

#include "FreqHoppingBase.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FREQDIST_EXPORT FreqHoppingInterface {

public:

    virtual frqdst::FreqHoppingBase* create_plugin(QObject* parent) = 0;
    virtual ~FreqHoppingInterface() {}

};

}

Q_DECLARE_INTERFACE(frqdst::FreqHoppingInterface, "frqdst.freqhopping.interface")

#endif // FREQDISTINTERFACE_H
