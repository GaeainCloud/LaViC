#ifndef EVENTPARAMDEF_H
#define EVENTPARAMDEF_H
#include "base_define.h"

#include <QString>
#include <QPair>
#include "eventdriver.h"

#define E_EVENT_TYPE_ID_PROCESS_TRIGGER (1)
#define E_EVENT_TYPE_ID_OODA_UPDATE (2)
#define E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS (3)

#define E_EVENT_PARAM_TYPE_PTR_OBJ (1)
#define E_EVENT_PARAM_TYPE_PROCESS_QUEUE_TRIGGER (2)

namespace eventparam
{
////////////////////////////////////////////////////////////////////////////////////////

class event_param_ptr_obj: public event_param_base
{
public:
    event_param_ptr_obj()
        :m_pObject(nullptr)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_ptr_obj(void * _pObject)
        :m_pObject(_pObject)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    void* m_pObject;
};

}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_OODA_UPDATE,
    E_EVENT_PROCESS_TYPE_PHYSICALLAYER,
    E_EVENT_PROCESS_TYPE_ECAL_PUBLISH
};

struct tagPhysicallayerItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    UINT64  m_agent_id;
};


#endif // EVENTDRIVER_H
