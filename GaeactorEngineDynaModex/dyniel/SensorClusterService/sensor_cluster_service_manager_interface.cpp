#pragma execution_character_set("utf-8")
#include "sensor_cluster_service_manager.h"
#include "sensor_cluster_service_manager_interface.h"
#include "ConnectionChannels.h"
#include "GaeaComm.h"
namespace sensorclusterservice {

SensorClusterServiceManagerInterface::SensorClusterServiceManagerInterface()
{
}


SensorClusterServiceManagerInterface & SensorClusterServiceManagerInterface::getInstance()
{
    static SensorClusterServiceManagerInterface commclusterservice;
    return commclusterservice;
}

void SensorClusterServiceManagerInterface::init()
{
#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB

    if(runningmode::RunningModeConfig::getInstance().get_MODE_USING_ENABLE_UPDATE_REDIS())
    {
#ifdef USING_TRANS_BY_ECAL
        UINT64 allocChannel = (UINT64)(E_TRANS_MSG_TYPE_IFFCODE_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETINFO_PUBLISH  |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_CONTENT_PUBLISH |
                                        E_TRANS_MSG_TYPE_UPDATETARGETHANDING_THREATSTATUS_PUBLISH
                                        );
        gaeacomm::GaeaComm::getInstance().conn_channel().initTransChannel(allocChannel);
#endif
    }
    SensorClusterServiceManager::getInstance().init();
    SensorClusterServiceManager::getInstance().run();
    SensorClusterServiceManager::getInstance().deal_status_to_gaeactor_hub_manager();

#endif
}

void SensorClusterServiceManagerInterface::deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata)
{
#ifdef USING_SENSORCLUSTERSERVICE_EXPORT_LIB
    SensorClusterServiceManager::getInstance().deal_agent_sensing_changed_data_callback(channelinfo, pdata);
#endif
}

SensorClusterServiceManagerInterface::~SensorClusterServiceManagerInterface()
{
}


}
