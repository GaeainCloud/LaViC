#ifndef AGENTCONTACTS_H
#define AGENTCONTACTS_H

#include <QString>
#include <QHash>
#include <atomic>
#include "gaeacomm_export_global.h"

namespace gaeacomm {

class GAEACOMM_EXPORT AgentContacts
{
public:

    /**
     * 
     * to get the instance of the shared memory pool as singleton.
     * 
    */
    static AgentContacts& getInstance();

    void addContactMutually(const QString& agentId1,
                            const QString& agentId2);

    void removeContactMutually(const QString& agentId1,
                               const QString& agentId2);

    /**
     * check if two agents are in contact
    */
    bool inContact(const QString& agentId1, 
                   const QString& agentId2);

private:

    AgentContacts() = default;
    ~AgentContacts() = default;
    AgentContacts(const AgentContacts&) = default;
    AgentContacts &operator=(const AgentContacts&) = default;

private:

#ifdef USE_COMM_SIMPLE_QHASH

    // agentid -> all other agentids in contact with this agentid
    QHash<QString, QStringList> agent_contacts_;
    // QHash<QString, AgentContact*> agent_contacts_;
#else defined(USE_COMM_LAN_REDIS)
    // use redis to sync contacts
#endif

    // initialization status of the singleton
    std::atomic<bool> initialized_ = false;

    // use the status to hold the routing table source
    std::atomic<bool> use_ideal_routing_ = false;



};

}

#endif // AGENTCONTACTS_H
