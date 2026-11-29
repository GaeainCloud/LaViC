#ifndef COMM_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#define COMM_CLUSTER_SERVICE_MANAGER_INTERFACE_H

#include "gaeactor_comm_define.h"

#include "CommClusterService_global.h"

namespace msg {
namespace CommStackFrameElement {
class msg_CommStackFrameElement;
class msg_CommStackFrameElement_Array;
};
};

namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
};
};



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef std::function<void (const COMM_CHANNEL_INFO &, const msg::CommStackFrameElement::msg_CommStackFrameElement *)> commstack_frame_callback;
namespace commclusterservice {

class COMMCLUSTERSERVICE_EXPORT CommClusterServiceManagerInterface
{
public:
    static CommClusterServiceManagerInterface & getInstance();
    ~CommClusterServiceManagerInterface();
    void init();
    void set_commstack_frame_callback(commstack_frame_callback _commstack_frame_callback);
    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
    void deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata);

private:
    void deal_commstack_frame_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement * pdata);
private:
    CommClusterServiceManagerInterface();
private:
    commstack_frame_callback m_commstack_frame_callback;
};
}
#endif // GAEACTOR_HUB_MANAGER_H
