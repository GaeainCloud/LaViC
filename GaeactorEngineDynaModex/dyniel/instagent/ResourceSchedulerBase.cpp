#include "ResourceSchedulerBase.h"
#include "InstagentGlobals.h"
#include "InstagentCommon.h"


namespace iagnt {

ResourceSchedulerBase::ResourceSchedulerBase(QObject *parent)
    : QObject(nullptr)
    , rscheduler_key_(QString("rschdlr_%1").arg(iagnt::InstagentCommon::generate_random_string()))
{
}

void ResourceSchedulerBase::from_json(const QJsonObject &json)
{
    InstagentRscSchedulerKeys k;
    this->plugin_name_ = json[k.key_pluginName].toString();
    this->rsc_type_ = static_cast<gaeacomm::COMM_RESOURCE_TYPE>(json[k.key_rscType].toInt());
    this->rscheduler_key_ = json[k.key_rSchedulerKey].toString();
    this->rscheduler_keyword_ = json[k.key_rSchedulerKeyword].toString();
    this->rscheduler_name_ = json[k.key_rSchedulerName].toString();
    this->rscheduler_name_i18n_ = json[k.key_rSchedulerNameI18n].toString();
}

void ResourceSchedulerBase::to_json(QJsonObject &tjson)
{
    QJsonObject json;
    InstagentRscSchedulerKeys k;
    json[k.key_pluginName] = this->plugin_name_;
    json[k.key_rscType] = this->rsc_type_;
    json[k.key_rSchedulerKey] = this->rscheduler_key_;
    json[k.key_rSchedulerKeyword] = this->rscheduler_keyword_;
    json[k.key_rSchedulerName] = this->rscheduler_name_;
    json[k.key_rSchedulerNameI18n] = this->rscheduler_name_i18n_;
    tjson = json;
}

bool ResourceSchedulerBase::is_resource_assigned_to(const QString &agentId)
{
    QMutexLocker locker(&mtx_assigned_);
    return this->agent_resource_scheduler_records_.contains(agentId)
           &&
           this->agent_resource_scheduler_records_.value(agentId);
}

void ResourceSchedulerBase::takeResourceBase(const QString &agentId)
{
    QMutexLocker locker(&mtx_take_);
    if (this->agent_resource_scheduler_records_.contains(agentId)) {
        return;
    }
    this->agent_resource_scheduler_records_.insert(agentId, true);
}

void ResourceSchedulerBase::recycleResourceBase(const QString &agentId)
{
    QMutexLocker locker(&mtx_recycle_);
    if (this->agent_resource_scheduler_records_.contains(agentId)) {
        this->agent_resource_scheduler_records_[agentId] = false;
        this->agent_resource_scheduler_records_.remove(agentId);
    }
}

void ResourceSchedulerBase::loadConfigFromJson(const QString &full_plugin_name)
{
    // use common functions to get settings json
    auto jsonpath = iagnt::InstagentCommon::get_rscheduler_plugin_json_path(full_plugin_name);
    auto json = iagnt::InstagentCommon::read_json_file_object(jsonpath);
    this->from_json(json);
    
}

void ResourceSchedulerBase::set_rscheduler_name_i18n(const QString &newRscheduler_name_i18n)
{
    rscheduler_name_i18n_ = newRscheduler_name_i18n;
}

void ResourceSchedulerBase::set_rscheduler_name(const QString &newRscheduler_name)
{
    rscheduler_name_ = newRscheduler_name;
}

QString ResourceSchedulerBase::rscheduler_name_i18n() const
{
    return rscheduler_name_i18n_;
}

QString ResourceSchedulerBase::rscheduler_name() const
{
    return rscheduler_name_;
}

QString ResourceSchedulerBase::rscheduler_keyword() const
{
    return rscheduler_keyword_;
}

gaeacomm::COMM_RESOURCE_TYPE ResourceSchedulerBase::rscheduler_resource_type() const
{
    return rsc_type_;
}

QString ResourceSchedulerBase::rscheduler_key() const
{
    return rscheduler_key_;
}

QString ResourceSchedulerBase::plugin_name() const
{
    return plugin_name_;
}

Instagent *ResourceSchedulerBase::agent() const
{
    return agent_;
}

void ResourceSchedulerBase::bind_agent(Instagent *newAgent)
{
    agent_ = newAgent;
}



}
