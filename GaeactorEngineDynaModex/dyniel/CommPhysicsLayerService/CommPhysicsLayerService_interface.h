#ifndef COMMPHYSICSLAYER_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#define COMMPHYSICSLAYER_CLUSTER_SERVICE_MANAGER_INTERFACE_H

#include "gaeactor_comm_define.h"

#include "CommPhysicsLayerService_global.h"



namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
namespace phylyr {

class COMMPHYSICALLAYERSERVICE_EXPORT CommPhysicalLayerServiceManagerInterface
{
public:
    static CommPhysicalLayerServiceManagerInterface & getInstance();
    void init();
    ~CommPhysicalLayerServiceManagerInterface();
    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
private:
    CommPhysicalLayerServiceManagerInterface();

};
}
#endif // COMMPHYSICSLAYER_CLUSTER_SERVICE_MANAGER_INTERFACE_H
