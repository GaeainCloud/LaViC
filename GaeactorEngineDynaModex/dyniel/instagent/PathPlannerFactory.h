#ifndef PATHPLANNERFACTORY_H
#define PATHPLANNERFACTORY_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "instagent_export_globals.h"

namespace iagnt {
class Instagent;
}

namespace iagnt {

class PathPlannerBase;
class INSTAGENT_EXPORT PathPlannerFactory : public QObject
{
    Q_OBJECT
public:
    explicit PathPlannerFactory(QObject *parent);

    static PathPlannerBase* build_pathplanner_or_null(const QString& plugin_full_name,
                                                      iagnt::Instagent* agent,
                                                      QObject* parent);
};

}



#endif // PATHPLANNERFACTORY_H
