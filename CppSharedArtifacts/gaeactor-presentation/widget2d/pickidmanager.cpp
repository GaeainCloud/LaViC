#pragma execution_character_set("utf-8")
#include "pickidmanager.h"
PickIdManager &PickIdManager::getInstance()
{
    static PickIdManager pickidmanager;
    return pickidmanager;
}

PickIdManager::~PickIdManager()
{

}

void PickIdManager::appendId(const EVENT_KEY_TYPE& id, E_ITEM_TYPE eType)
{
    auto _pickidmapitor = std::find_if(m_pickidmap.begin(),
                                       m_pickidmap.end(),
                                       [&](const std::unordered_map<uint32_t,std::tuple<EVENT_KEY_TYPE, glm::vec4, E_ITEM_TYPE>>::value_type & vt){
                                           return std::get<0>(vt.second).sensorid == id.sensorid &&
                                               std::get<0>(vt.second).entityid == id.entityid &&
                                               std::get<0>(vt.second).sensingmediaid == id.sensingmediaid;
                                       });
    if(_pickidmapitor == m_pickidmap.end())
    {
        static uint32_t cl = 0xff000000;
//        std::cout<<std::hex<<" add pick color "<< id.sensorid <<" color "<< cl<< std::endl;
        m_pickidmap.insert(std::make_pair(cl, std::make_tuple(id, color_cast(cl), eType)));
        cl++;
    }
}

void PickIdManager::removeId(const EVENT_KEY_TYPE& id)
{
    auto _pickidmapitor = std::find_if(m_pickidmap.begin(),
                                       m_pickidmap.end(),
                                       [&](const std::unordered_map<uint32_t,std::tuple<EVENT_KEY_TYPE, glm::vec4, E_ITEM_TYPE>>::value_type & vt){
                                           return std::get<0>(vt.second).sensorid == id.sensorid &&
                                                  std::get<0>(vt.second).entityid == id.entityid &&
                                                  std::get<0>(vt.second).sensingmediaid == id.sensingmediaid;
                                       });
    if(_pickidmapitor != m_pickidmap.end())
    {
        m_pickidmap.erase(_pickidmapitor);
    }
}

glm::vec4 PickIdManager::getColor(const EVENT_KEY_TYPE &id)
{
    auto _pickidmapitor = std::find_if(m_pickidmap.begin(),
                                       m_pickidmap.end(),
                                       [&](const std::unordered_map<uint32_t,std::tuple<EVENT_KEY_TYPE, glm::vec4, E_ITEM_TYPE>>::value_type & vt){
                                           return std::get<0>(vt.second).sensorid == id.sensorid &&
                                                  std::get<0>(vt.second).entityid == id.entityid &&
                                                  std::get<0>(vt.second).sensingmediaid == id.sensingmediaid;
                                       });
    if(_pickidmapitor != m_pickidmap.end())
    {
        auto cl = std::get<1>(_pickidmapitor->second);
        return cl;
    }
    return glm::vec4();
}

std::tuple<EVENT_KEY_TYPE, PickIdManager::E_ITEM_TYPE> PickIdManager::getId(uint32_t color)
{
    auto _pickidmapitor = m_pickidmap.find(color);
    if(_pickidmapitor != m_pickidmap.end())
    {
        return std::make_tuple(std::get<0>(_pickidmapitor->second),std::get<2>(_pickidmapitor->second));
    }
    return std::make_tuple(EVENT_KEY_TYPE{0,0,0}, E_ITEM_TYPE_UNKNOWN);
}

PickIdManager::PickIdManager(QObject *parent)
{
}


glm::vec4 PickIdManager::color_cast(uint32_t color)
{
    glm::vec4 c;
    c.r = (color         & 0xFF) / 255.0F;
    c.g = ((color >>  8) & 0xFF) / 255.0F;
    c.b = ((color >> 16) & 0xFF) / 255.0F;
    c.a = ((color >> 24) & 0xFF) / 255.0F;

    return c;
}

