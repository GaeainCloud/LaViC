#ifndef sensorfusionunit_loc_hgt_by_index_trace_H
#define sensorfusionunit_loc_hgt_by_index_trace_H

#include "SensorClusterPlugins.h"

class sensorfusionunit_loc_hgt_by_index_trace
    : public snscr::SensorFusionUnitBase
    , public snscr::SensorFusionUnitInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorfusionunit_loc_hgt_by_index_trace.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorFusionUnitInterface)

public:
    sensorfusionunit_loc_hgt_by_index_trace(QObject* parent = nullptr);
    virtual ~sensorfusionunit_loc_hgt_by_index_trace();
    
    snscr::SensorFusionUnitBase* create_plugin(QObject* parent = nullptr) override;

    virtual QString register_target(const quint64 &sensorcluster_id,
                                    const quint64 &target_id,
                                    const quint64 &modsig,
                                    const quint64 &route_id,
                                    const double &longitude,
                                    const double &latitude,
                                    const double &height,
                                    const int &height_ref) override;


private:

    const QString native_plugin_name_ = "sensorfusionunit_loc_hgt_by_index";

};





#endif // sensorfusionunit_loc_hgt_by_index_trace_H
