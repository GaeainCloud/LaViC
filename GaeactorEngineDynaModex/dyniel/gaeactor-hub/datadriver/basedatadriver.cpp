#pragma execution_character_set("utf-8")
#include "tbb/concurrent_hash_map.h"
#include "tbb/blocked_range.h"
#include "tbb/parallel_for.h"
#include "basedatadriver.h"
#include <QJsonObject>
#include <QJsonArray>

BaseDataDriver::BaseDataDriver(E_DRIVER_TYPE _driver_type, uint64_t _id, const QString &agentkey, const QJsonObject &pagentjson, QObject *parent)
    :QObject(parent)
    ,m_driver_type(_driver_type)
    ,m_id(_id)
    ,m_agentkey(agentkey)
{
    if(pagentjson.contains("AgentUsageLabel") && pagentjson["AgentUsageLabel"].isArray())
    {
        auto AgentUsageLabel = pagentjson["AgentUsageLabel"].toArray();
        for(auto AgentUsageLabelitem : AgentUsageLabel)
        {
            m_AgentUsageLabelstr.append(AgentUsageLabelitem.toString());
        }
    }
    if(pagentjson.contains("agentName") && pagentjson["agentName"].isString())
    {
        agentName = pagentjson["agentName"].toString();
    }

    if(pagentjson.contains("agentDesc") && pagentjson["agentDesc"].isString())
    {
        agentDesc = pagentjson["agentDesc"].toString();
    }
}

BaseDataDriver::~BaseDataDriver()
{

}

BaseDataDriver::E_DRIVER_TYPE BaseDataDriver::driver_type() const
{
    return m_driver_type;
}

uint64_t BaseDataDriver::id() const
{
    return m_id;
}

QString BaseDataDriver::getIdStr() const
{
    return QString::number(m_id);
}

void BaseDataDriver::setId(uint64_t newId)
{
    m_id = newId;
}

quint64 BaseDataDriver::get_instagent_id() const
{
    return 0;
}

bool BaseDataDriver::is_need_step()
{
    return true;
}

QStringList BaseDataDriver::AgentUsageLabelstr() const
{
    return m_AgentUsageLabelstr;
}

QString BaseDataDriver::getAgentName() const
{
    return agentName;
}

QString BaseDataDriver::getAgentDesc() const
{
    return agentDesc;
}

QString BaseDataDriver::agentkey() const
{
    return m_agentkey;
}

void BaseDataDriver::setagentkey(const QString &agentkey)
{
    m_agentkey = agentkey;
}

QString BaseDataDriver::iffcode() const
{
    return QString();
}

void BaseDataDriver::setIffcode(const QString &newIffcode)
{
}

QStringList BaseDataDriver::clusterCodesjsa() const
{
    return QStringList();
}

void BaseDataDriver::setClusterCodesjsa(const QStringList &newClusterCodesjsa)
{
}

QString BaseDataDriver::agentLabel() const
{
    return QString();
}

void BaseDataDriver::setagentLabel(const QString &agentLabel)
{
}

