#include "InstagentStopCondition.h"

namespace iagnt {

InstagentStopCondition::InstagentStopCondition(QObject *parent)
    : QObject(nullptr)
{

}

void InstagentStopCondition::from_json(const QJsonObject &jo)
{
    AgentStopConditionKeys c;
    this->type_ = static_cast<iagnt::AgentStoppingType>(jo[c.key_stopCondType].toInt());
    this->vicinity_distance_ = jo[c.key_vicinityDist].toDouble();
}

void InstagentStopCondition::to_json(QJsonObject &jo)
{
    AgentStopConditionKeys c;
    jo[c.key_stopCondType] = this->type();
    jo[c.key_vicinityDist] = this->vicinity_distance();
}

double InstagentStopCondition::vicinity_distance() const
{
    return vicinity_distance_;
}

void InstagentStopCondition::set_vicinity_distance(double newVicinity_distance)
{
    vicinity_distance_ = newVicinity_distance;
}

AgentStoppingType InstagentStopCondition::type() const
{
    return type_;
}

void InstagentStopCondition::set_type(AgentStoppingType newType)
{
    type_ = newType;
}

}
