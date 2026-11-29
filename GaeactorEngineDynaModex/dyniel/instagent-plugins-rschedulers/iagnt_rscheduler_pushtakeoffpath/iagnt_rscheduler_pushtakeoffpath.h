#ifndef iagnt_rscheduler_pushtakeoffpath_H
#define iagnt_rscheduler_pushtakeoffpath_H


#include "ResourcesSchedulerPlugins.h"

namespace iagnt {
class Instagent;
}

class iagnt_rscheduler_pushtakeoffpath
    : public iagnt::ResourceSchedulerBase
    , public iagnt::ResourceSchedulerInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "iagnt_rscheduler_pushtakeoffpath.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(iagnt::ResourceSchedulerInterface)

public:
    iagnt_rscheduler_pushtakeoffpath(QObject* parent = nullptr);
    virtual ~iagnt_rscheduler_pushtakeoffpath();

    iagnt::ResourceSchedulerBase* create_plugin(QObject* parent = nullptr) override;

    /**
     * @brief take_resource
     * @param borrower_agentId，分配资源对象的AgentId
     * @param rscType，分配的资源类型
     * @param err, 返回错误
     * @return 当前插件所属的Agent的资源的rscKey
     */
    virtual QString take_resource(const QString& borrower_agentId,
                                  gaeacomm::COMM_RESOURCE_TYPE& rscType,
                                  int& err) override;

    /**
     * @brief recycle_resource
     * 回收分配的资源
     * @param agentId
     * @param err
     */
    virtual void recycle_resource(const QString& borrower_agentId,
                                  int& err) override;

    /**
     * @brief initialize_resources
     * 初始化资源准备，一般资源都来自于绑定的agent中的数据
     * @param agent
     */
    virtual void initialize_resources(iagnt::Instagent *agent);

private:

    const QString native_plugin_name_ = "iagnt_rscheduler_pushtakeoffpath";

    // the assigned destination poiKeyword bind with the borrower_agentId
    // poiKeyword sequence -> borrower_agentId
    QMap<QStringList, QString> assigned_poikeyword_sequence_map_;


};





#endif // iagnt_rscheduler_pushtakeoffpath_H
