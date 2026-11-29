#include "Agent.h"
#include "AgentGlobals.h"

agnt::Agent::Agent(QObject *parent)
{

}

void agnt::Agent::from_json(const QJsonObject &jo)
{
    AgentKeys c;
    this->agentkey_ = jo[c.key_agent_key].toString().toUtf8();

}

void agnt::Agent::to_json(QJsonObject &jo)
{

}

QByteArray agnt::Agent::agentkey() const
{
    return agentkey_;
}

void agnt::Agent::setAgentkey(const QByteArray &new_agentkey)
{
    agentkey_ = new_agentkey;
}


namespace agnt {
int Agent::missionable() const
{
    return missionable_;
}

void Agent::setMissionable(int newMissionable)
{
    missionable_ = newMissionable;
}

int Agent::operatable() const
{
    return operatable_;
}

void Agent::setOperatable(int newOperatable)
{
    operatable_ = newOperatable;
}

QString Agent::checkStepExpression(const int exprtype, const QString &expression)
{
    return QString();
}

void Agent::initStep(const int exprtype, const QString &expression)
{

}

void Agent::stepfeedback(/*  Feedback data structure from Gaeactor(TM), A-alpha-B sending to B  */)
{

}

}
