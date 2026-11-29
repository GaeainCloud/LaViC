#ifndef EVENTPARAMDEF_H
#define EVENTPARAMDEF_H
#include "base_define.h"

#include <QString>
#include <QJsonArray>
#include "eventdriver.h"

#define E_EVENT_TYPE_ID_HEARTBEAT (1)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER (2)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER_GENERATE_ACTION (3)
#define E_EVENT_TYPE_ID_PROCESS_TRIGGER_DEALSEND_ACTION (4)
#define E_EVENT_TYPE_ID_OODA_UPDATE (6)


#define E_EVENT_PARAM_TYPE_TRIGGER_HEART_BEAT (1)
#define E_EVENT_PARAM_TYPE_PTR_OBJ (2)


#define E_EVENT_PLUGIN_TYPE_AGENT_CHECK (1)
#define E_EVENT_PLUGIN_TYPE_AGENT_TRIGGER_ACTION (2)
#define E_EVENT_PLUGIN_TYPE_AGENT_TRIGGER_DEALSEND_ACTION (2)

namespace eventparam
{
class event_param_ptr_obj: public event_param_base
{
public:
    event_param_ptr_obj()
        :m_pObject(nullptr),
        m_e_event_plugin_type(E_EVENT_PLUGIN_TYPE_UNKWON)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_ptr_obj(const UINT64& _agentid,
                        void * _pObject,
                        const E_EVENT_PLUGIN_TYPE& _e_event_plugin_type)
        :m_agentid(_agentid),
        m_pObject(_pObject),
        m_e_event_plugin_type(_e_event_plugin_type)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    UINT64 m_agentid;
    void* m_pObject;
    E_EVENT_PLUGIN_TYPE m_e_event_plugin_type;
};

class event_param_trigger_action_ptr_obj: public event_param_base
{
public:
    event_param_trigger_action_ptr_obj()
        :m_pObject(nullptr),
        m_e_event_plugin_type(E_EVENT_PLUGIN_TYPE_UNKWON)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_trigger_action_ptr_obj(const UINT64& _agentid,
                                       const QString& _doctSignature,
                                       const UINT64& _action_index,
                                       const QString& _agent_iffcode,
                                       const QString& _handing_id_key,
                                       void * _pObject,
                                       const E_EVENT_PLUGIN_TYPE& _e_event_plugin_type)
        :m_agentid(_agentid),
        m_doctSignature(_doctSignature),
        m_action_index(_action_index),
        m_agent_iffcode(_agent_iffcode),
        m_handing_id_key(_handing_id_key),
        m_pObject(_pObject),
        m_e_event_plugin_type(_e_event_plugin_type)
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    UINT64 m_agentid;
    QString m_doctSignature;
    UINT64 m_action_index;
    QString m_agent_iffcode;
    QString m_handing_id_key;
    void* m_pObject;
    E_EVENT_PLUGIN_TYPE m_e_event_plugin_type;
};


class event_param_trigger_dealsend_action: public event_param_base
{
public:
    event_param_trigger_dealsend_action()
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
    event_param_trigger_dealsend_action(const UINT64& _agentid,
                                        const QString& _doctSignature,
                                        const UINT64& _action_index,
                                        const QString& _agent_iffcode,
                                        const QString& _handing_id_key,
                                        QJsonArray &&_cmds)
        :m_agentid(_agentid),
        m_doctSignature(_doctSignature),
        m_action_index(_action_index),
        m_agent_iffcode(_agent_iffcode),
        m_handing_id_key(_handing_id_key),
        m_cmds(std::move(_cmds))
    {
        m_event_param_type=E_EVENT_PARAM_TYPE_PTR_OBJ;
    };
public:
    UINT64 m_agentid;
    QString m_doctSignature;
    UINT64 m_action_index;
    QString m_agent_iffcode;
    QString m_handing_id_key;
    QJsonArray m_cmds;
};
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////////////////
enum E_EVENT_PROCESS_TYPE
{
    E_EVENT_PROCESS_TYPE_OODA_UPDATE,
    E_EVENT_PROCESS_TYPE_DOCTRINE,
    E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_ACTION,
    E_EVENT_PROCESS_TYPE_AGENT_TRIGGER_DEALSEND_ACTION,
};

struct tagDdoctrineItem
{
    E_EVENT_PROCESS_TYPE m_process_type;
    /////////////////////////////////////////////////////
    E_EVENT_PLUGIN_TYPE e_event_plugin_type;
    UINT64  m_agent_id;
    UINT64  m_event_id;
    void* m_pObject;
    QString m_agent_iffcode;
    QString m_handing_id_key;
    QString m_doctSignature;
    UINT64 m_action_index;
    QJsonArray m_cmds;
};

#endif // EVENTDRIVER_H
