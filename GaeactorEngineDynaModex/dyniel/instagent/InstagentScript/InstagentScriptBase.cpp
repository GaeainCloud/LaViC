#include "InstagentScriptBase.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "ScriptEngineMIMORef.h"
#endif
#include "GengineCommon.h"
#include "script/AgentHandle.h"

namespace iagnt {


#if 0
InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE InstagentScriptBase::m_script_version = InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK;
#else
InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE InstagentScriptBase::m_script_version = InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT;
#endif


InstagentScriptBase::InstagentScriptBase(QObject *parent)
    : QObject(nullptr)
    , script_id_(gng::GengineCommon::generate_random_positive_uint64())
    , script_lang_(0)
    , m_reevaluate_callback(nullptr)
    , m_AgentScript(nullptr)
    , m_AgentHandle(nullptr)
{

}

InstagentScriptBase::~InstagentScriptBase()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(this->script_)
    {
        delete this->script_;
    }
#endif
}

void InstagentScriptBase::from_json(const QJsonObject &jo)
{
    InstagentScriptKeys c;
    auto sid = jo[c.key_scriptId].toString();
    if (sid.size() != 0)
    {
        QStringList id_list = sid.split("_");
        if(id_list.size()==1)
        {
            this->script_id_ = id_list.at(0).toULongLong();
        }
        else if(id_list.size()==2)
        {
            this->script_id_ = id_list.at(1).toULongLong();
        }
    }
    if (this->script_id_ == 0)
    {
        this->script_id_ = gng::GengineCommon::generate_random_positive_uint64();
    }
    this->script_lang_ = jo[c.key_scriptLang].toInt();
    switch(this->script_lang_)
    {
    case 0:
    default: {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
//        this->script_ = new iagnt::ScriptEngineMIMO();
        this->script_ = new iagnt::ScriptEngineMIMORef();
#endif
        break;
    }

    }
}

void InstagentScriptBase::to_json(QJsonObject &jo)
{
    InstagentScriptKeys c;
    jo[c.key_scriptId] = QString::number(this->script_id_);
    jo[c.key_scriptLang] = this->script_lang_;
}

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
ScriptEngineInterf *InstagentScriptBase::script() const
{
    return script_;
}
#endif

bool InstagentScriptBase::well_engaged() const
{
    return well_engaged_;
}

void InstagentScriptBase::set_well_engaged(bool new_well_engaged)
{
    well_engaged_ = new_well_engaged;
}

ScriptEngineIdType InstagentScriptBase::script_id() const
{
    return script_id_;
}

void InstagentScriptBase::set_script_version(E_EVALUATE_SCRIPT_TYPE version)
{
    m_script_version = version;
}

InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE InstagentScriptBase::get_script_version()
{
    return m_script_version;
}


void InstagentScriptBase::set_agent_script(VariablesSpace::AgentScript* _AgentScript)
{
    m_AgentScript = _AgentScript;
}

void InstagentScriptBase::set_agent_handle(VariablesSpace::AgentHandle* _AgentHandle)
{
    m_AgentHandle = _AgentHandle;
}

void InstagentScriptBase::set_reevaluate_callback(reevaluate_callback _reevaluate_callback)
{
    m_reevaluate_callback = std::move(_reevaluate_callback);
}

}
