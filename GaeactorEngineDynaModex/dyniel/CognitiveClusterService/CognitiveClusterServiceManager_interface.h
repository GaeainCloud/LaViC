#ifndef COGNITIVE_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#define COGNITIVE_CLUSTER_SERVICE_MANAGER_INTERFACE_H

#include "gaeactor_comm_define.h"

#include "CognitiveClusterService_global.h"



namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Changed_array;
class msg_Agent_Sensing_Changed_array;
};
};



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
namespace cognitiveclusterservice {

typedef std::function<void (const BYTE *, const UINT32 &)> ex_deal_sendata_callback;
class COGNITIVECLUSTERSERVICE_EXPORT CognitiveClusterServiceManagerInterface
{
public:
    static CognitiveClusterServiceManagerInterface & getInstance();
    void init();
    ~CognitiveClusterServiceManagerInterface();


    void set_deal_data_send_callback(ex_deal_sendata_callback _ex_deal_sendata_callback);


    void deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata);
    void deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata);
private:
    void deal_deal_data_send_callback(const BYTE *pOrignaldata, const UINT32 &iOrignallen);
private:
    CognitiveClusterServiceManagerInterface();
    ex_deal_sendata_callback m_ex_deal_sendata_callback;

};
}
#endif // COGNITIVE_CLUSTER_SERVICE_MANAGER_INTERFACE_H
