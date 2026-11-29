#ifndef iagnt_pathplanner_trailercar_v1_H
#define iagnt_pathplanner_trailercar_v1_H


#include "PathPlannerPlugins.h"

namespace iagnt {
class Instagent;
}

class iagnt_pathplanner_trailercar_v1
    : public iagnt::PathPlannerBase
    , public iagnt::PathPlannerInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_pathplanner_trailercar_v1.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::PathPlannerInterface)

public:
    iagnt_pathplanner_trailercar_v1(QObject* parent = nullptr);
    virtual ~iagnt_pathplanner_trailercar_v1();

    iagnt::PathPlannerBase* create_plugin(QObject* parent = nullptr) override;

    virtual iagnt::PathPlanningResult pathplan(const arma::vec5& P,
                                       const arma::vec5& PEX,
                                       const arma::vec5& PBN,
                                       const arma::vec5& PBNEX,
                                       const QList<arma::vec5>& BoundPoints) override;

private:

    const QString native_plugin_name_ = "iagnt_pathplanner_trailercar_v1";


};





#endif // iagnt_pathplanner_trailercar_v1_H
