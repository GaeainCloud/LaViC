#ifndef AGENTDYNIEL_H
#define AGENTDYNIEL_H

#include <QObject>
#include "Agent.h"

namespace agnt {

class AgentDyniel : public Agent
{
    Q_OBJECT
public:
    explicit AgentDyniel(QObject *parent = nullptr);

    virtual void step();

private:

};

}


#endif // AGENTDYNIEL_H
