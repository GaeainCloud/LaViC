#ifndef DOCTRINE_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#define DOCTRINE_CLUSTER_SERVICE_MANAGER_INTERFACE_H

#include "gaeactor_comm_define.h"

#include "DoctrineClusterService_global.h"



namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
namespace doctrineclusterservice {
typedef std::function<void (const QString&)> ex_exec_cmd_callback;
class DOCTRINESERVICE_EXPORT DoctrineClusterServiceManagerInterface
{
public:
    static DoctrineClusterServiceManagerInterface & getInstance();
    ~DoctrineClusterServiceManagerInterface();

    void init();
    void set_exec_cmd_callback(ex_exec_cmd_callback _exec_cmd_callback);

    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
private:
    void deal_exec_cmd_callback(const QString &cmdstr);

private:
    DoctrineClusterServiceManagerInterface();
private:
    ex_exec_cmd_callback m_ex_exec_cmd_callback;

};
}
#endif // DOCTRINE_CLUSTER_SERVICE_MANAGER_INTERFACE_H
