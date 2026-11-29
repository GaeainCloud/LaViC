#ifndef RCSFACTORY_H
#define RCSFACTORY_H

#include <QObject>
#include "RCSPlugins.h"
#include <atomic>
#include "RCS_export_globals.h"

namespace rcsmdl {

class RCSBase;
class RCS_EXPORT RCSFactory : public QObject
{
    Q_OBJECT
public:
    explicit RCSFactory(QObject *parent = nullptr);

    static RCSBase* build_RCS_or_null(const QString& plugin_full_name);

    static RCSBase* build_RCS_default();

    static RCSBase* build_RCS_by_index(const quint8& plugin_index);

    static void initialize();

private:

    static std::atomic_bool initialized_;
    static QMap<quint8, QString> plugin_index_plugin_name_mapping_;

};

}



#endif // RCSFACTORY_H
