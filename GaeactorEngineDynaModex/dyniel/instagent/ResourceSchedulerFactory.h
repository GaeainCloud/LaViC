#ifndef RESOURCESCHEDULERFACTORY_H
#define RESOURCESCHEDULERFACTORY_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class ResourceSchedulerBase;
class INSTAGENT_EXPORT ResourceSchedulerFactory : public QObject
{
    Q_OBJECT
public:
    explicit ResourceSchedulerFactory(QObject *parent);

    static ResourceSchedulerBase* build_rscheduler_or_null(const QString& plugin_full_name,
                                                           Instagent* agent,
                                                           QObject* parent);


};

}

#endif // RESOURCESCHEDULERFACTORY_H
