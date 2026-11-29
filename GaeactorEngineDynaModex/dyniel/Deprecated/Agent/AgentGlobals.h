#ifndef AGENTGLOBALS_H
#define AGENTGLOBALS_H

#include <QString>
#include <QList>
#include <armadillo>

namespace agnt {

struct AgentKeys {

    const QString key_agent_key = "agentKey";
    const QString key_agent_name = "agentName";
    const QString key_agent_name_i18n = "agentNameI18n";

    const QString key_missionable = "missionable";

};



}



#endif // AGENTGLOBALS_H
