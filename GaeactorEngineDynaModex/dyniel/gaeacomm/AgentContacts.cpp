#include "AgentContacts.h"
#include <QSettings>

namespace gaeacomm {

AgentContacts &AgentContacts::getInstance()
{
    // use Myers singleton pattern
    static AgentContacts instance;
    // check if the singleton is initialized
    if (!instance.initialized_) {
#ifdef USE_COMM_SIMPLE_QHASH
    // if using QHash, it is not necessary to load contacts from other resource, the contacts update by GaeaScript
#elif defined(USE_COMM_LAN_REDIS)
        // use redis to sync and initialize current contacts
#else
#endif

        // get settings from lavic.ini file
        QSettings settings("lavic.ini", QSettings::IniFormat);

        // get the status of reading the source of routing table
        instance.use_ideal_routing_ = settings.value("use_ideal_routing", true).toBool();

        // initialize the singleton with atomic operation
        instance.initialized_ = true;
    }
    return instance;
}

void AgentContacts::addContactMutually(const QString &agentId1, const QString &agentId2)
{

#ifdef USE_COMM_SIMPLE_QHASH
    auto add_contact = [this](const QString &agentId1, const QString &agentId2){
        // add contact to the agentid1
        if (agent_contacts_.contains(agentId1)) {
            // agentid1 exists
            QStringList& agentid1_contacts = agent_contacts_[agentId1];
            if (!agentid1_contacts.contains(agentId2)) {
                // agentid2 does not exist
                agentid1_contacts.append(agentId2);
            }
        } else {
            // agentid1 does not exist
            QStringList agentid1_contacts;
            agentid1_contacts.append(agentId2);
            agent_contacts_.insert(agentId1, agentid1_contacts);
        }
    };

//    if (agentId1 == agentId2) {
//        return;
//    }

    add_contact(agentId1, agentId2);
    add_contact(agentId2, agentId1);
#elif defined(USE_COMM_LAN_REDIS)
    // use redis to sync and initialize current contacts
#else
#endif
}

void AgentContacts::removeContactMutually(const QString &agentId1, const QString &agentId2)
{
#ifdef USE_COMM_SIMPLE_QHASH
    auto remove_contact = [this](const QString &agentId1, const QString &agentId2){
        if (agent_contacts_.contains(agentId1)) {
            // agentid1 exists
            QStringList& agentid1_contacts = agent_contacts_[agentId1];
            if (agentid1_contacts.contains(agentId2)) {
                // agentid2 exists
                agentid1_contacts.removeOne(agentId2);
            }
        }
    };

    if (agentId1 == agentId2) {
        return;
    }

    remove_contact(agentId1, agentId2);
    remove_contact(agentId2, agentId1);
#elif defined(USE_COMM_LAN_REDIS)
    // use redis to sync and initialize current contacts
#else
#endif
}

bool AgentContacts::inContact(const QString &agentId1, const QString &agentId2)
{
#ifdef USE_COMM_SIMPLE_QHASH
    if (!this->agent_contacts_.contains(agentId1)) {
        return false;
    }
    auto agentIds = this->agent_contacts_.value(agentId1);
    return agentIds.contains(agentId2);
#elif defined(USE_COMM_LAN_REDIS)
    // use redis to sync and initialize current contacts
#else
    return false;
#endif
}

}

