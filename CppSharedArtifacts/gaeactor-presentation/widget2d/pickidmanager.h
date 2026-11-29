#ifndef PICKIDMANAGER_H
#define PICKIDMANAGER_H
#include <QObject>
#include "head_define.h"
#include "glm/vec4.hpp"

#include "gaeactor_presentation_global.h"
class GAEACTOR_PRESENTATION_EXPORT PickIdManager:public QObject
{
    Q_OBJECT
public:
    enum E_ITEM_TYPE
    {
        E_ITEM_TYPE_UNKNOWN,
        E_ITEM_TYPE_NORMAL,
        E_ITEM_TYPE_PAIR,
        E_ITEM_TYPE_ICON,
    };
    static PickIdManager & getInstance();
    virtual ~PickIdManager();
    void appendId(const EVENT_KEY_TYPE& id, E_ITEM_TYPE eType);
    void removeId(const EVENT_KEY_TYPE& id);
    glm::vec4 getColor(const EVENT_KEY_TYPE& id);
    std::tuple<EVENT_KEY_TYPE, E_ITEM_TYPE> getId(uint32_t color);
private:
    glm::vec4 color_cast(uint32_t color);
private:
    PickIdManager(QObject *parent = nullptr);
    std::unordered_map<uint32_t,std::tuple<EVENT_KEY_TYPE, glm::vec4,E_ITEM_TYPE>> m_pickidmap;
};

#endif // PICKIDMANAGER_H
