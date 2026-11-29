#ifndef FREQHOPPING_H
#define FREQHOPPING_H

#include "FreqHoppingBase.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FREQDIST_EXPORT FreqHopping
{
public:
    static FreqHoppingBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // FREQHOPPING_H
