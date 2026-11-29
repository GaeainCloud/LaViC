#ifndef SensorFusionUnitBASE_H
#define SensorFusionUnitBASE_H

#include <QObject>
#include <armadillo>
#include <QMutex>
#include <QList>
//#include "GaeaComm.h"
//#include "ConnectionGraph.h"
#include <QHash>
#include "sensorcluster_export_globals.h"

namespace snscr {


class SENSORCLUSTER_EXPORT SensorFusionUnitBase : public QObject
{
    Q_OBJECT
public:
    explicit SensorFusionUnitBase(QObject *parent = nullptr);

    /**
     * @brief initialize
     * 初始化传感器融合器算法核心
     *
     */
    virtual void initialize(quint64 sensor_fusion_unit_id);

    /**
     * @brief register_sensorcluster_id
     * 将sensorcluster_id提前注册到传感器簇列表中，如果没有注册到这个列表中，后面注册target处理数据融合时会被忽略
     * @param sensorcluster_id
     */
    void register_sensorcluster_id(const quint64& sensorcluster_id);

    /**
     * @brief register_target
     * 某一个子集传感器
     * @param sensorcluster_id 插件实例化时的Id，表示插件实例会被当前的fusion unit接受参与融合
     * @param target_id
     * @param modsig
     * @param longitude
     * @param latitude
     * @param height
     * @param height_ref
     * @return TargetFusionId，返回融合后的目标融合Id，这个Id将作为后续目标处理的基本依据Id
     */
    virtual QString register_target(const quint64 &sensorcluster_id,
                                    const quint64 &target_id,
                                    const quint64 &modsig,
                                    const quint64 &route_id,
                                    const double &longitude,
                                    const double &latitude,
                                    const double &height,
                                    const int &height_ref);

    /**
     * @brief get_handling_agent_id
     * @return
     */
    virtual QString get_handling_agent_id();

    quint64 sensor_fusion_unit_id() const;

    /**
     * @brief sensorcluster_ids
     * 已经注册并参与数据融合的传感器sensorcluster_id实例化列表
     * @return
     */
    QList<quint64> sensorcluster_ids() const;

protected:

    quint64 m_sensor_fusion_unit_id = 0;

    /**
     * @brief m_sensorcluster_ids
     *
     * sensorcluster id -> timestamp
     *
     */
    QHash<quint64, qint64> m_sensorcluster_ids;




};




}



#endif // SensorFusionUnitBASE_H
