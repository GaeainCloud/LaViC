#pragma execution_character_set("utf-8")
#include "CommPhysicalLayerServiceManager.h"
#include "CommPhysicsLayerService_interface.h"
#include "ConnectionChannels.h"
#include "GaeaComm.h"
namespace phylyr {

CommPhysicalLayerServiceManagerInterface::CommPhysicalLayerServiceManagerInterface()
{
}


CommPhysicalLayerServiceManagerInterface & CommPhysicalLayerServiceManagerInterface::getInstance()
{
    static CommPhysicalLayerServiceManagerInterface commclusterservice;
    return commclusterservice;
}

void CommPhysicalLayerServiceManagerInterface::init()
{
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATESENSINGGRAPH_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATEEDGE_PUBLISH);

        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);

    }
    CommPhysicalLayerServiceManager::getInstance().start();
    CommPhysicalLayerServiceManager::getInstance().deal_status_to_gaeactor_hub_manager();
#endif
}

void CommPhysicalLayerServiceManagerInterface::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
#ifdef USING_COMMPHYSICALLAYERSERVICE_EXPORT_LIB
    CommPhysicalLayerServiceManager::getInstance().deal_agent_changed_data_callback(channelinfo, pdata);
#endif
}

CommPhysicalLayerServiceManagerInterface::~CommPhysicalLayerServiceManagerInterface()
{
}


}
