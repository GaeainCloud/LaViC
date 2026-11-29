#include "AgentSpaceManager.h"

#include "include/chaiscript/chaiscript.hpp"
#include "include/chaiscript/chaiscript_stdlib.hpp"

#include "ScriptHelper.h"
#include "AgentHandle.h"

#include <list>
#include <sstream>
#include <iomanip>
namespace VariablesSpace {



AgentSpaceManager::AgentSpaceManager()
    :m_pVariables(nullptr)
    , m_pWps(nullptr)
    ,m_pActionsVariables(nullptr)
    , m_var_update_callback_func(nullptr)
{
}

AgentSpaceManager::~AgentSpaceManager()
{
}

void AgentSpaceManager::init(DATATYPE_MAP_S2STATE* _CustomParams, DATATYPE_MAP_S2STATE* _pWps, DATATYPE_MAP_S2MSTATE* _ActionsParams, DATATYPE_MAP_S2MSTATE* poisParams)
{
    m_pVariables=_CustomParams;
    m_pWps = _pWps;
    m_pActionsVariables=_ActionsParams;
    m_pPoisVariables = poisParams;
}

#if 0 
AgentSpaceManager::AgentSpaceManager(const AgentSpaceManager& other)
{
    if (this != &other) // 自赋值检查
    {
        m_pVariables = other.m_pVariables;
        m_pActionsVariables = other.m_pActionsVariables;
    }
}

AgentSpaceManager& AgentSpaceManager::operator=(const AgentSpaceManager& other)
{
    if (this != &other) // 自赋值检查
    {
        m_pVariables = other.m_pVariables;
        m_pActionsVariables = other.m_pActionsVariables;
    }
    return *this;
}
#endif



/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool AgentSpaceManager::is_contains_variable(const std::string& statename)
{
    if (m_pVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pVariables->find(statename) != m_pVariables->end())
        {
            return true;
        }
    }
    return false;
}
std::optional<std::reference_wrapper<StateSpace>> AgentSpaceManager::getVariable(const std::string&statename)
{
    if (m_pVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pVariables->find(statename) != m_pVariables->end())
        {
            return (*m_pVariables)[statename];
        }
    }
    return std::nullopt;
}


void AgentSpaceManager::updateVariableValid()
{
    if (m_pVariables)
    {
        //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
        auto itor = m_pVariables->begin();
        while (itor != m_pVariables->end())
        {
            itor->second.setValid(true);
            itor++;
        }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool AgentSpaceManager::is_contains_Wps(const std::string& statename)
{
    if (m_pWps)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pWps->find(statename) != m_pWps->end())
        {
            return true;
        }
    }
    return false;
}
std::optional<std::reference_wrapper<StateSpace>> AgentSpaceManager::getWps(const std::string& statename)
{
    if (m_pWps)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pWps->find(statename) != m_pWps->end())
        {
            return (*m_pWps)[statename];
        }
    }
    return std::nullopt;
}


void AgentSpaceManager::updateWpsValid()
{
    if (m_pWps)
    {
        //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
        auto itor = m_pWps->begin();
        while (itor != m_pWps->end())
        {
            itor->second.setValid(true);
            itor++;
        }
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool AgentSpaceManager::is_contains_ActionsVariable(const std::string& actionname, const std::string& statename)
{
    if (m_pActionsVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pActionsVariables->find(actionname) != m_pActionsVariables->end())
        {
            if ((*m_pActionsVariables)[actionname].find(statename) != (*m_pActionsVariables)[actionname].end())
            {
                return true;
            }
        }
    }
    return false;
}

std::optional<std::reference_wrapper<StateSpace>> AgentSpaceManager::getActionsVariable(const std::string& actionname, const std::string& statename)
{
    if (m_pActionsVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pActionsVariables->find(actionname) != m_pActionsVariables->end())
        {
            if ((*m_pActionsVariables)[actionname].find(statename) != (*m_pActionsVariables)[actionname].end())
            {
                return (*m_pActionsVariables)[actionname][statename];
            }
        }
    }
    return std::nullopt;
}

void AgentSpaceManager::updateActionsVariableValid(const std::string& actionname)
{
    if (m_pActionsVariables)
    {
        //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pActionsVariables->find(actionname) != m_pActionsVariables->end())
        {
            auto itor = (*m_pActionsVariables)[actionname].begin();
            while (itor != (*m_pActionsVariables)[actionname].end())
            {
                itor->second.setValid(true);
                itor++;
            }
        }
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
bool AgentSpaceManager::is_contains_PoisVariable(const std::string& actionname, const std::string& statename)
{
    if (m_pPoisVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pPoisVariables->find(actionname) != m_pPoisVariables->end())
        {
            if ((*m_pPoisVariables)[actionname].find(statename) != (*m_pPoisVariables)[actionname].end())
            {
                return true;
            }
        }
    }
    return false;
}

std::optional<std::reference_wrapper<StateSpace>> AgentSpaceManager::getPoisVariable(const std::string& actionname, const std::string& statename)
{
    if (m_pPoisVariables)
    {
        //QReadLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pPoisVariables->find(actionname) != m_pPoisVariables->end())
        {
            if ((*m_pPoisVariables)[actionname].find(statename) != (*m_pPoisVariables)[actionname].end())
            {
                return (*m_pPoisVariables)[actionname][statename];
            }
        }
    }
    return std::nullopt;
}

void AgentSpaceManager::updatePoisVariableValid(const std::string& actionname)
{
    if (m_pPoisVariables)
    {
        //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
        if (m_pPoisVariables->find(actionname) != m_pPoisVariables->end())
        {
            auto itor = (*m_pPoisVariables)[actionname].begin();
            while (itor != (*m_pPoisVariables)[actionname].end())
            {
                itor->second.setValid(true);
                itor++;
            }
        }
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


void AgentSpaceManager::var_update_callback(const QString& var_name)
{
    if (m_var_update_callback_func)
    {
        m_var_update_callback_func(var_name);
    }
}
void AgentSpaceManager::set_var_update_callback_func(StateSpace::variables_update_trigger_callback _var_update_trigger_callback)
{
    m_var_update_callback_func = std::move(_var_update_trigger_callback);
}

}


