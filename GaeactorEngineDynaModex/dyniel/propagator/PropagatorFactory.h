#ifndef PROPAGATORFACTORY_H
#define PROPAGATORFACTORY_H

#include <QObject>
#include "PropagatorPlugins.h"
#include "propagator_export_globals.h"

namespace ppgt {

class PropagatorBase;
class PROPAGATOR_EXPORT PropagatorFactory : public QObject
{
    Q_OBJECT
public:
    explicit PropagatorFactory(QObject *parent = nullptr);

    static PropagatorBase* build_propagator_or_null(const QString& plugin_full_name);

    static ppgt::PropagatorBase * build_propagator_by_plugin_index(int plugin_index);

    static void initialize();

private:

    static std::atomic_bool initialized_;
    static QMap<quint8, QString> plugin_index_plugin_name_mapping_;

};

}



#endif // PROPAGATORFACTORY_H
