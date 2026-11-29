#pragma execution_character_set("utf-8")
#include "DoctrineClusterServiceManager.h"
#include "DoctrineClusterService_interface.h"
#include "ConnectionChannels.h"
#include "GaeaComm.h"
namespace doctrineclusterservice {

DoctrineClusterServiceManagerInterface::DoctrineClusterServiceManagerInterface()
    :m_ex_exec_cmd_callback(nullptr)
{
}


DoctrineClusterServiceManagerInterface & DoctrineClusterServiceManagerInterface::getInstance()
{
    static DoctrineClusterServiceManagerInterface commclusterservice;
    return commclusterservice;
}

void DoctrineClusterServiceManagerInterface::init()
{
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB

    DoctrineClusterServiceManager::getInstance().init();
    DoctrineClusterServiceManager::getInstance().run();
    DoctrineClusterServiceManager::getInstance().deal_status_to_gaeactor_hub_manager();

#endif
}

void DoctrineClusterServiceManagerInterface::deal_agent_changed_data_callback(const COMM_CHANNEL_INFO &channelinfo, const msg::ProcessTransInfo::msg_Agent_Changed_array *pdata)
{
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
    DoctrineClusterServiceManager::getInstance().deal_agent_changed_data_callback(channelinfo, pdata);
#endif
}

void DoctrineClusterServiceManagerInterface::deal_exec_cmd_callback(const QString &cmdstr)
{
    if(m_ex_exec_cmd_callback)
    {
        m_ex_exec_cmd_callback(cmdstr);
    }
}

DoctrineClusterServiceManagerInterface::~DoctrineClusterServiceManagerInterface()
{
}

void DoctrineClusterServiceManagerInterface::set_exec_cmd_callback(ex_exec_cmd_callback _exec_cmd_callback)
{
    m_ex_exec_cmd_callback = std::move(_exec_cmd_callback);
#ifdef USING_DOCTRINESERVICE_EXPORT_LIB
    DoctrineClusterServiceManager::getInstance().set_exec_cmd_callback(std::bind(&DoctrineClusterServiceManagerInterface::deal_exec_cmd_callback,this, std::placeholders::_1));
#endif
}


}
