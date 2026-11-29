#pragma execution_character_set("utf-8")
#include "CognitiveClusterServiceManager.h"
#include "CognitiveClusterServiceManager_interface.h"
#include "ConnectionChannels.h"
#include "GaeaComm.h"
#include "runningmodeconfig.h"
namespace cognitiveclusterservice {

CognitiveClusterServiceManagerInterface::CognitiveClusterServiceManagerInterface()
{
}


CognitiveClusterServiceManagerInterface & CognitiveClusterServiceManagerInterface::getInstance()
{
    static CognitiveClusterServiceManagerInterface commclusterservice;
    return commclusterservice;
}

void CognitiveClusterServiceManagerInterface::init()
{
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_UPDATETARGETHANDING_COGNITIVEPLUGIN_PUBLISH);
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif
    }
    CognitiveClusterServiceManager::getInstance().init();
    CognitiveClusterServiceManager::getInstance().run();
    CognitiveClusterServiceManager::getInstance().deal_status_to_gaeactor_hub_manager();

#endif
}

void CognitiveClusterServiceManagerInterface::deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata)
{
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    CognitiveClusterServiceManager::getInstance().deal_agent_sensing_changed_data_callback(channelinfo, pdata);
#endif
}

void CognitiveClusterServiceManagerInterface::deal_deal_data_send_callback(const BYTE *pOrignaldata, const UINT32 &iOrignallen)
{
    if(m_ex_deal_sendata_callback)
    {
        m_ex_deal_sendata_callback(pOrignaldata, iOrignallen);
    }
}

CognitiveClusterServiceManagerInterface::~CognitiveClusterServiceManagerInterface()
{
}

void CognitiveClusterServiceManagerInterface::set_deal_data_send_callback(ex_deal_sendata_callback _ex_deal_sendata_callback)
{
    m_ex_deal_sendata_callback = std::move(_ex_deal_sendata_callback);
    CognitiveClusterServiceManager::getInstance().set_deal_data_send_callback(std::bind(&CognitiveClusterServiceManagerInterface::deal_deal_data_send_callback,this, std::placeholders::_1,std::placeholders::_2));
}

void CognitiveClusterServiceManagerInterface::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
#ifdef USING_COGNITIVECLUSTERSERVICE_EXPORT_LIB
    CognitiveClusterServiceManager::getInstance().deal_agent_changed_data_callback(channelinfo, pdata);
#endif
}


}
