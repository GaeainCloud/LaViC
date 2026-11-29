#ifndef EVENTPARAMDEF_H
#define EVENTPARAMDEF_H
#include "base_define.h"

#include <QString>
#include "eventdriver.h"


#define E_EVENT_TYPE_ID_OODA_UPDATE (1)
#define E_EVENT_TYPE_ID_ECAL_PUBLISH_COMMSTACKFRAME (2)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEAL_RECV_FRAME (3)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER_APP_2_DATALINK_FRAME_QUEUE (4)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER_DATALINK_2_APP_FRAME_QUEUE (5)

#define E_EVENT_PARAM_TYPE_PTR_OBJ (1)
#define E_EVENT_PARAM_TYPE_PROCESS_QUEUE_TRIGGER (2)

#define E_EVENT_PLUGIN_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE (1)
#define E_EVENT_PLUGIN_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE (2)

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

class event_param_process_queue: public event_param_base
{
public:
    event_param_process_queue()
        :m_e_event_plugin_type(E_EVENT_PLUGIN_TYPE_UNKWON)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PROCESS_QUEUE_TRIGGER;
    };
    event_param_process_queue(const UINT64& _agentid,
                              const QString& _usage,
                        E_EVENT_PLUGIN_TYPE _e_event_plugin_type)
        :
        m_agentid(_agentid),
        m_usage(_usage),
        m_e_event_plugin_type(_e_event_plugin_type)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PROCESS_QUEUE_TRIGGER;
    };
public:
    UINT64 m_agentid;
    QString m_usage;
    E_EVENT_PLUGIN_TYPE m_e_event_plugin_type;
};
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#include "CommStackGlobals.h"

enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_OODA_UPDATE,
    E_EVENT_PROCESS_TYPE_EVENT,
    E_EVENT_PROCESS_TYPE_COMM_STACK_RECV,
    E_EVENT_PROCESS_TYPE_COMM_STACK_SEND,
    E_EVENT_PROCESS_TYPE_COMM_STACK_ROUTE,
    E_EVENT_PROCESS_TYPE_PROCESS_APP_2_DATALINK_FRAME_QUEUE,
    E_EVENT_PROCESS_TYPE_PROCESS_DATALINK_2_APP_FRAME_QUEUE,
    E_EVENT_PROCESS_TYPE_ECAL_COMMSTACK_FRAME
};

struct tagCommFrameItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    uint64_t toagentid;
    QString tousages;
    cmmstk::CommStackFrameElement frameitem;
};

struct tagEventEcalFrameItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
};

#endif // EVENTDRIVER_H
