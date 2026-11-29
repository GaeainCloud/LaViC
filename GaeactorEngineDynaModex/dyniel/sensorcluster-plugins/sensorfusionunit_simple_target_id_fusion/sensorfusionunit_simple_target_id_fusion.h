#ifndef sensorfusionunit_simple_target_id_fusion_H
#define sensorfusionunit_simple_target_id_fusion_H

#include "SensorClusterPlugins.h"

class sensorfusionunit_simple_target_id_fusion
    : public snscr::SensorFusionUnitBase
    , public snscr::SensorFusionUnitInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorfusionunit_simple_target_id_fusion.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorFusionUnitInterface)

public:
    sensorfusionunit_simple_target_id_fusion(QObject* parent = nullptr);
    virtual ~sensorfusionunit_simple_target_id_fusion();
    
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

    const QString native_plugin_name_ = "sensorfusionunit_simple_target_id_fusion";

    /**
     * @brief target_mappings_
     *
     */
    QHash<QString, QString> target_mappings_;


};





#endif // sensorfusionunit_simple_target_id_fusion_H
