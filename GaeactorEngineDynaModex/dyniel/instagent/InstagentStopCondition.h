#ifndef INSTAGENTSTOPCONDITION_H
#define INSTAGENTSTOPCONDITION_H

#include <QObject>
#include "InstagentGlobals.h"
#include <QJsonObject>
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT InstagentStopCondition : public QObject
{
    Q_OBJECT
public:

    explicit InstagentStopCondition(QObject *parent = nullptr);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    double vicinity_distance() const;
    void set_vicinity_distance(double newVicinity_distance);

    AgentStoppingType type() const;
    void set_type(AgentStoppingType newType);

private:

    AgentStoppingType type_;
    double vicinity_distance_ = 1.0;



};


}



#endif // INSTAGENTSTOPCONDITION_H
