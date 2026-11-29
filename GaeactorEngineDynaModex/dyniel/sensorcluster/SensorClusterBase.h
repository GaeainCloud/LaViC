#ifndef SENSORCLUSTERBASE_H
#define SENSORCLUSTERBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include "ConnectionGraph.h"
#include "sensorcluster_export_globals.h"
#include "SensorFusionUnitBase.h"

namespace gaeacomm {
struct SensingConnection;
};

namespace ppgt {
class PropagatorBase;
}

namespace frqdst {
class FreqHoppingBase;
};

namespace ggph {
class GainGraphBase;
};

namespace snscr {

class SENSORCLUSTER_EXPORT SensorClusterBase : public QObject
{
    Q_OBJECT
public:
    explicit SensorClusterBase(QObject *parent = nullptr);

    /**
     * @brief initialize
     * 初始化传感器算法核心
     *
     */
    virtual void initialize(const quint64 &agnt_bid,
                            const quint64 &sensor_modsig_id,
                            const quint64 &m_sensorCoreId,
                            snscr::SensorFusionUnitBase * _pSensorFusionUnitBase,
                            const QJsonObject &sensorCorePluginSettings);

    virtual void inputCmd(const QString &cmdinfotype, const QJsonObject &cmdPluginSettings);

    /**
     * @brief sense_target_route
     *
     * 传感器算法核心主要的逻辑是，提取sensing connections中的A-alpha-B数据从而更新识别发现的目标列表
     * 这个识别发现目标的列表就是情报板列表
     *
     */
    virtual void sense_target_route() = 0;

    virtual QList<quint64> route_ids_ordered() = 0;

    virtual const QList<arma::vec4>& get_route(quint64 route_id) = 0;

    const quint64& agnt_bid() const;

    const quint64& sensor_modsig_id() const;

    const quint64& sensorCoreId() const;

    const QJsonObject& sensorCorePluginSettings() const;
    /**
     * @brief jsr
     * 计算干信比
     * @param jsc
     * @param ssc
     * @return Jam-to-Signal Ratio in dB
     */
    const double jsr(gaeacomm::SensingConnection* jsc, gaeacomm::SensingConnection* ssc);

protected:

    ppgt::PropagatorBase*    get_propagator_or_create(quint64 modsig, int plugin_index);
    frqdst::FreqHoppingBase* get_freqhopping_or_create(quint64 modsig, int plugin_index);
    ggph::GainGraphBase*     get_gaingraph_or_create(quint64 modsig, int plugin_index);

protected:

    /**
     * @brief sensing_conns_mtx_
     * 感知链接数据更新锁
     */
    QMutex sensing_conns_mtx_;

    /**
     * @brief sns_conn_list_
     * 传感器感知核心对象
     */
    gaeacomm::SensingConnectionHash echosense_conn_list_valid;
    gaeacomm::SensingConnectionHash interference_conn_list_valid;
    gaeacomm::SensingConnectionHash suppression_conn_list_valid;


    gaeacomm::SensingConnectionHash echosense_conn_list_invalid;
    gaeacomm::SensingConnectionHash interference_conn_list_invalid;
    gaeacomm::SensingConnectionHash suppression_conn_list_invalid;
private:

    /**
     * @brief agnt_bid_
     * 回波信号接收者的agentId
     */
    quint64 agnt_bid_ = 0;

    /**
     * @brief sensor_modsig_id_
     * 当前这个传感器的ModSigId值
     */
    quint64 sensor_modsig_id_ = 0;

    quint64 m_sensorClusterId = 0;

    QJsonObject m_sensorCorePluginSettings;

protected:
    snscr::SensorFusionUnitBase * m_pSensorFusionUnitBase;

protected:


    /**
     * @brief propagators
     * modsig to propagator
     */
    QHash<quint64, ppgt::PropagatorBase*> propagators;

    /**
     * @brief freqhoppings
     * modsig to freqhopping
     */
    QHash<quint64, frqdst::FreqHoppingBase*> freqhoppings;

    /**
     * @brief gaingraphs
     * modsig to gaingraph
     */
    QHash<quint64, ggph::GainGraphBase*> gaingraphs;
};




}



#endif // SENSORCLUSTERBASE_H
