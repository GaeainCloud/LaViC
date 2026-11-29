#ifndef GainGraphFACTORY_H
#define GainGraphFACTORY_H

#include <QObject>
#include "GainGraphPlugins.h"
#include <atomic>
#include "GainGraph_export_globals.h"

namespace ggph {

class GainGraphBase;
class GainGraph_EXPORT GainGraphFactory : public QObject
{
    Q_OBJECT
public:
    explicit GainGraphFactory(QObject *parent = nullptr);

    static GainGraphBase* build_gaingraph_or_null(const QString& plugin_full_name);

    static GainGraphBase* build_gaingraph_default();

    static GainGraphBase* build_gaingraph_by_index(const quint8& plugin_index);

    static void initialize();

private:

    static std::atomic_bool initialized_;
    static QMap<quint8, QString> plugin_index_plugin_name_mapping_;

};

}



#endif // GainGraphFACTORY_H
