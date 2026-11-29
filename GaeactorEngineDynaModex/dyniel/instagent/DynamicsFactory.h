#ifndef DYNAMICSFACTORY_H
#define DYNAMICSFACTORY_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include "DynamicsSettings.h"
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class DynamicsBase;
class INSTAGENT_EXPORT DynamicsFactory : public QObject
{
    Q_OBJECT
public:
    explicit DynamicsFactory(QObject *parent = nullptr);

    static DynamicsBase* build_dynamics_or_null(const DynamicsSettings& dynsettings,
                                                Instagent* agent,
                                                QObject* parent);


};

}


#endif // DYNAMICSFACTORY_H
