#ifndef FREQHOPPINGFACTORY_H
#define FREQHOPPINGFACTORY_H

#include <QObject>
#include "FreqDistPlugins.h"
#include "freqdist_export_globals.h"

namespace frqdst {

class FreqHoppingBase;
class FREQDIST_EXPORT FreqHoppingFactory : public QObject
{
    Q_OBJECT
public:
    explicit FreqHoppingFactory(QObject *parent = nullptr);

    static FreqHoppingBase* build_freqhopping_or_null(const QString& plugin_full_name);
    static FreqHoppingBase* build_freqhopping_by_pluginindex_or_null(int plugin_index);

    static void initialize();
private:

    static std::atomic_bool initialized_;
    static QMap<quint8, QString> plugin_index_plugin_name_mapping_;

};

}



#endif // FREQHOPPINGFACTORY_H
