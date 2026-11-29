#ifndef RESOURCESCHEDULERBASE_H
#define RESOURCESCHEDULERBASE_H

#include <QObject>
#include <QHash>
#include <QMutex>
#include "GaeaCommGlobals.h"
#include "Instagent.h"
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class INSTAGENT_EXPORT ResourceSchedulerBase : public QObject
{
    Q_OBJECT
public:
    explicit ResourceSchedulerBase(QObject *parent);

    void from_json(const QJsonObject& json);
    void to_json(QJsonObject& json);

    bool is_resource_assigned_to(const QString& agentId);

    /**
     * @brief take_resource
     * @param agentId，分配资源对象的AgentId
     * @param rscType，分配的资源类型
     * @param err, 返回错误
     * @return 当前插件所属的Agent的资源的rscKey
     */
    virtual QString take_resource(const QString& agentId,
                                  gaeacomm::COMM_RESOURCE_TYPE& rscType,
                                  int& err) = 0;
    virtual void recycle_resource(const QString& agentId,
                                  int& err) = 0;

    Instagent *agent() const;
    void bind_agent(Instagent *newAgent);

    QString plugin_name() const;

    QString rscheduler_key() const;

    gaeacomm::COMM_RESOURCE_TYPE rscheduler_resource_type() const;

    QString rscheduler_keyword() const;

    QString rscheduler_name() const;

    QString rscheduler_name_i18n() const;

    void set_rscheduler_name(const QString &newRscheduler_name);

    void set_rscheduler_name_i18n(const QString &newRscheduler_name_i18n);

protected:

    void takeResourceBase(const QString& agentId);
    void recycleResourceBase(const QString& agentId);
    void loadConfigFromJson(const QString& full_plugin_name);

private:

    QMutex mtx_assigned_;
    QMutex mtx_take_;
    QMutex mtx_recycle_;

    Instagent* agent_ = nullptr;
    /**
     * @brief agent_resource_scheduler_records_
     */
    QHash<QString, bool> agent_resource_scheduler_records_;

private:

    gaeacomm::COMM_RESOURCE_TYPE rsc_type_;
    QString plugin_name_;
    QString rscheduler_key_;
    QString rscheduler_keyword_;
    QString rscheduler_name_;
    QString rscheduler_name_i18n_;



};

}



#endif // RESOURCESCHEDULERBASE_H
