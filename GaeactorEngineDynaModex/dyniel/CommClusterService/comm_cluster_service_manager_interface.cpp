#pragma execution_character_set("utf-8")
#include "comm_cluster_service_manager.h"
#include "comm_cluster_service_manager_interface.h"
namespace commclusterservice {

CommClusterServiceManagerInterface::CommClusterServiceManagerInterface()
    :m_commstack_frame_callback(nullptr)
{
}

void CommClusterServiceManagerInterface::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    CommClusterServiceManager::getInstance().deal_agent_changed_data_callback(channelinfo, pdata);
#endif
}

void CommClusterServiceManagerInterface::deal_receive_protobuf_data_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::CommStackFrameElement::msg_CommStackFrameElement_Array *pdata)
{
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    CommClusterServiceManager::getInstance().deal_receive_protobuf_data_callback(channelinfo, pdata);
#endif
}

void CommClusterServiceManagerInterface::deal_commstack_frame_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::CommStackFrameElement::msg_CommStackFrameElement *pdata)
{
    if(m_commstack_frame_callback)
    {
        m_commstack_frame_callback(channelinfo, pdata);
    }
}

CommClusterServiceManagerInterface & CommClusterServiceManagerInterface::getInstance()
{
    static CommClusterServiceManagerInterface commclusterservice;
    return commclusterservice;
}

void CommClusterServiceManagerInterface::set_commstack_frame_callback(commstack_frame_callback _commstack_frame_callback)
{
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    m_commstack_frame_callback = std::move(_commstack_frame_callback);
    CommClusterServiceManager::getInstance().set_commstack_frame_callback(std::bind(&CommClusterServiceManagerInterface::deal_commstack_frame_data_callback,this, std::placeholders::_1, std::placeholders::_2));
#endif
}

CommClusterServiceManagerInterface::~CommClusterServiceManagerInterface()
{
}

void CommClusterServiceManagerInterface::init()
{
#ifdef USING_COMMCLUSTERSERVICE_EXPORT_LIB
    CommClusterServiceManager::getInstance().init();
    CommClusterServiceManager::getInstance().run();
    CommClusterServiceManager::getInstance().deal_status_to_gaeactor_hub_manager();
#endif
}


}
