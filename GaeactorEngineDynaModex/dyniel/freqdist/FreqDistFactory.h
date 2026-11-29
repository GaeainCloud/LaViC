#ifndef FREQDISTFACTORY_H
#define FREQDISTFACTORY_H

#include <QObject>
#include "FreqDistPlugins.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FreqDistBase;
class FREQDIST_EXPORT FreqDistFactory : public QObject
{
    Q_OBJECT
public:
    explicit FreqDistFactory(QObject *parent = nullptr);

    static FreqDistBase* build_freqdist_or_null(const QString& plugin_full_name, QObject* parent);

};

}



#endif // FREQDISTFACTORY_H
