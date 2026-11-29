#ifndef AGENTINSTAGENT_H
#define AGENTINSTAGENT_H

#include <QObject>
#include "Agent.h"

#include "Instagent.h"

namespace agnt {

class AgentInstagent : public Agent
{
    Q_OBJECT
public:
    explicit AgentInstagent(QObject *parent = nullptr);

    virtual void step();

private:

    iagnt::Instagent* iagnt_ = nullptr;

};
}

#endif // AGENTINSTAGENT_H
