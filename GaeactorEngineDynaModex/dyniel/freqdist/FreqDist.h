#ifndef FREQDIST_H
#define FREQDIST_H

#include "FreqDistBase.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FREQDIST_EXPORT FreqDist
{
public:
    static FreqDistBase* get(const QString& plugin_name,
                               QObject* parent = nullptr);


};

}




#endif // FREQDIST_H
