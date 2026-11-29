#include "eventdriverEx.h"
#include "../configmanager.h"

#define MIN_TIMEOUT (1)

namespace eventutils
{

GaeactorHubUVEventDriver::GaeactorHubUVEventDriver(QObject *pParent /*= nullptr*/)
    :UVEventDriver(pParent)
{

}

GaeactorHubUVEventDriver::~GaeactorHubUVEventDriver()
{

}

double GaeactorHubUVEventDriver::get_running_speed()
{
    return geactorhub::ConfigManager::getInstance().runningspeed();
}

uint64_t GaeactorHubUVEventDriver::get_heartbeat_one_second_sim_step_second()
{
    return geactorhub::ConfigManager::getInstance().heartbeat_one_second_sim_step_second();
}

uint64_t GaeactorHubUVEventDriver::get_old_heartbeat_one_second_sim_step_second()
{
    return geactorhub::ConfigManager::getInstance().old_heartbeat_one_second_sim_step_second();
}


uint64_t GaeactorHubUVEventDriver::get_mintimeout()
{
    return MIN_TIMEOUT;
}

GaeactorHubEventDriver::GaeactorHubEventDriver(QObject *pParent /*= nullptr*/)
    :EventDriver(pParent)
{

}

GaeactorHubEventDriver::~GaeactorHubEventDriver()
{

}

double GaeactorHubEventDriver::get_running_speed()
{
    return geactorhub::ConfigManager::getInstance().runningspeed();
}

uint64_t GaeactorHubEventDriver::get_heartbeat_one_second_sim_step_second()
{
    return geactorhub::ConfigManager::getInstance().heartbeat_one_second_sim_step_second();
}

uint64_t GaeactorHubEventDriver::get_old_heartbeat_one_second_sim_step_second()
{
    return geactorhub::ConfigManager::getInstance().old_heartbeat_one_second_sim_step_second();
}


uint64_t GaeactorHubEventDriver::get_mintimeout()
{
    return MIN_TIMEOUT;
}
};



