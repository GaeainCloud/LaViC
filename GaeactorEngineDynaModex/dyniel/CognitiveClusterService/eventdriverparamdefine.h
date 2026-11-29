#ifndef EVENTPARAMDEF_H
#define EVENTPARAMDEF_H
#include "base_define.h"

#include <QString>
#include "eventdriver.h"

#define E_EVENT_TYPE_ID_PROCESS_TRIGGER (3)
#define E_EVENT_TYPE_ID_OODA_UPDATE (4)
#define E_EVENT_TYPE_ID_ECAL_PUBLISH_PROCESS (5)


#define E_EVENT_PARAM_TYPE_TRIGGER_HEART_BEAT (1)
#define E_EVENT_PARAM_TYPE_PTR_OBJ (2)


#define E_EVENT_PLUGIN_TYPE_IFF (1)
#define E_EVENT_PLUGIN_TYPE_SWSIGF (2)
#define E_EVENT_PLUGIN_TYPE_EMSIGF (3)
#define E_EVENT_PLUGIN_TYPE_KG (4)


namespace eventparam
{
////////////////////////////////////////////////////////////////////////////////////////

class event_param_ptr_obj: public event_param_base
{
public:
    event_param_ptr_obj()
        :m_pObject(nullptr),
        m_e_event_plugin_type(E_EVENT_PLUGIN_TYPE_UNKWON)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_ptr_obj(void * _pObject,
                        E_EVENT_PLUGIN_TYPE _e_event_plugin_type)
        :m_pObject(_pObject),
        m_e_event_plugin_type(_e_event_plugin_type)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    void* m_pObject;
    E_EVENT_PLUGIN_TYPE m_e_event_plugin_type;
};


}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_OODA_UPDATE,
    E_EVENT_PROCESS_TYPE_ASSESS_IFF,
    E_EVENT_PROCESS_TYPE_ECAL_PUBLISH
};

struct tagAssessIffItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    E_EVENT_PLUGIN_TYPE e_event_plugin_type;
    UINT64  m_event_id;
    void* m_pObject;
};

#endif // EVENTDRIVER_H
