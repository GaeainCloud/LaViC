#ifndef iagnt_pathplanner_hybrid_astar_1vehicle_H
#define iagnt_pathplanner_hybrid_astar_1vehicle_H

#include <pybind11/numpy.h>
#include <pybind11/embed.h>

#include <pybind11/stl.h>
#include <array>
#include <vector>
using namespace pybind11::literals;
namespace py = pybind11;

#include "PathPlannerPlugins.h"

namespace iagnt {
class Instagent;
}

class iagnt_pathplanner_hybrid_astar_1vehicle
    : public iagnt::PathPlannerBase
    , public iagnt::PathPlannerInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_pathplanner_hybrid_astar_1vehicle.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::PathPlannerInterface)

public:
    iagnt_pathplanner_hybrid_astar_1vehicle(QObject* parent = nullptr);
    virtual ~iagnt_pathplanner_hybrid_astar_1vehicle();

    iagnt::PathPlannerBase* create_plugin(QObject* parent = nullptr) override;

    virtual iagnt::PathPlanningResult pathplan(const arma::vec5& P,
                                               const arma::vec5& PEX,
                                               const arma::vec5& PBN,
                                               const arma::vec5& PBNEX,
                                               const QList<arma::vec5>& BoundPoints) override;

private:

    const QString native_plugin_name_ = "iagnt_pathplanner_hybrid_astar_1vehicle";


};





#endif // iagnt_pathplanner_hybrid_astar_1vehicle_H
