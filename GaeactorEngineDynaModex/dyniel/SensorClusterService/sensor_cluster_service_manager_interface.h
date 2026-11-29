#ifndef SENSOR_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#define SENSOR_CLUSTER_SERVICE_MANAGER_INTERFACE_H
#include "gaeactor_comm_define.h"

#include "SensorClusterService_global.h"



namespace msg {
namespace ProcessTransInfo {
class msg_Agent_Sensing_Changed_array;
};
};



///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
namespace sensorclusterservice {

class SENSORCLUSTERSERVICE_EXPORT SensorClusterServiceManagerInterface
{
public:
    static SensorClusterServiceManagerInterface & getInstance();
    ~SensorClusterServiceManagerInterface();
    void init();
    void deal_agent_sensing_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const ::msg::ProcessTransInfo::msg_Agent_Sensing_Changed_array *pdata);
private:
    SensorClusterServiceManagerInterface();

};
}
#endif // SENSOR_CLUSTER_SERVICE_MANAGER_INTERFACE_H
