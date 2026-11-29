#ifndef sensorcluster_foo_H
#define sensorcluster_foo_H

#include "SensorClusterPlugins.h"

class sensorcluster_foo
    : public snscr::SensorClusterBase
    , public snscr::SensorClusterInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "sensorcluster_foo.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(snscr::SensorClusterInterface)

public:
    sensorcluster_foo(QObject* parent = nullptr);
    virtual ~sensorcluster_foo();
    
    snscr::SensorClusterBase* create_plugin(QObject* parent = nullptr) override;

    virtual void initialize(const quint64& agnt_bid,
                            const quint64& sensor_modsig_id,
                            const quint64& _sensorClusterId,
                            snscr::SensorFusionUnitBase * _pSensorFusionUnitBase,
                            const QJsonObject &sensorCorePluginSettings) override;

    virtual void sense_target_route() override;

    virtual QList<quint64> route_ids_ordered() override;

    virtual const QList<arma::vec4>& get_route(quint64 route_id) override;

private:

    const QString native_plugin_name_ = "sensorcluster_foo";

    QList<arma::vec4> rt_route_;


};





#endif // sensorcluster_foo_H
