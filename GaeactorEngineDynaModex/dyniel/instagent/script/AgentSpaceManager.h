#ifndef AGENTSPACEMANAGER_H
#define AGENTSPACEMANAGER_H
#include <QObject>

#include <QReadWriteLock>

#include "StateSpace.h"

#include "instagent_export_globals.h"
#include "InstagentVariable.h"

namespace chaiscript
{
    class ChaiScript;
};

namespace VariablesSpace {


#define PARSE_VALUE_TYPE(VALUE_TYPE)\
    else if(std::is_same<T, VALUE_TYPE>::value)\
    {\
        stateDataType = E_##VALUE_TYPE;\
    }\


class INSTAGENT_EXPORT AgentSpaceManager
{
public:
    AgentSpaceManager();

    ~AgentSpaceManager();

    void init(DATATYPE_MAP_S2STATE* _CustomParams, DATATYPE_MAP_S2STATE* _pWps, DATATYPE_MAP_S2MSTATE* _ActionsParams, DATATYPE_MAP_S2MSTATE* poisParams);


    template<class T>
    E_DATATYPE getVariableType(const T& defaultval)
    {
        E_DATATYPE stateDataType = E_DATATYPE_NULL;
        if ((std::is_floating_point<T>::value) ||
            (std::is_same<T, float>::value))
        {
            stateDataType = E_DATATYPE_NUMERICAL;
        }


        PARSE_VALUE_TYPE(DATATYPE_BOOL)
        PARSE_VALUE_TYPE(DATATYPE_CHAR)
        PARSE_VALUE_TYPE(DATATYPE_INTEGER_8)
        PARSE_VALUE_TYPE(DATATYPE_INTEGER_16)
        PARSE_VALUE_TYPE(DATATYPE_INTEGER_32)
        PARSE_VALUE_TYPE(DATATYPE_UINTEGER_8)
        PARSE_VALUE_TYPE(DATATYPE_UINTEGER_16)
        PARSE_VALUE_TYPE(DATATYPE_UINTEGER_32)
        PARSE_VALUE_TYPE(DATATYPE_INTEGER)
        PARSE_VALUE_TYPE(DATATYPE_ID)
        PARSE_VALUE_TYPE(DATATYPE_NUMERICAL)
        PARSE_VALUE_TYPE(DATATYPE_STRING)
        PARSE_VALUE_TYPE(DATATYPE_POSITION)
        PARSE_VALUE_TYPE(DATATYPE_LOCATION)
        PARSE_VALUE_TYPE(DATATYPE_ATTITUDE)
        PARSE_VALUE_TYPE(DATATYPE_WAYPOINT)


        PARSE_VALUE_TYPE(DATATYPE_BOOLS)
        PARSE_VALUE_TYPE(DATATYPE_CHARS)
        PARSE_VALUE_TYPE(DATATYPE_BYTES)
        PARSE_VALUE_TYPE(DATATYPE_NUMERICALS)
        PARSE_VALUE_TYPE(DATATYPE_INTEGERS)
        PARSE_VALUE_TYPE(DATATYPE_IDS)
        PARSE_VALUE_TYPE(DATATYPE_STRINGS)
        PARSE_VALUE_TYPE(DATATYPE_POSITIONS)
        PARSE_VALUE_TYPE(DATATYPE_LOCATIONS)
        PARSE_VALUE_TYPE(DATATYPE_ATTITUDES)
        PARSE_VALUE_TYPE(DATATYPE_WAYPOINTS)

        PARSE_VALUE_TYPE(DATATYPE_MAP_S2b)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2C)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2S)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2I8)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2I16)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2I32)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2I64)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2U8)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2U16)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2U32)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2ID)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2N)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2P)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2L)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2A)
        PARSE_VALUE_TYPE(DATATYPE_MAP_S2W)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2b)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2C)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2S)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2I8)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2I16)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2I32)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2I64)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2U8)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2U16)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2U32)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2ID)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2N)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2P)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2L)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2A)
        PARSE_VALUE_TYPE(DATATYPE_MAP_I2W)

        return stateDataType;
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    template<class T>
    void createVariable(const std::string& statename, const T& defaultval, iagnt::AgentIdType _agent_id, iagnt::InstagentVariable* pInstagentVariable = nullptr)
    {
        if (m_pVariables)
        {
            //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
            auto itor = m_pVariables->find(statename);
            if (itor == m_pVariables->end())
            {
                E_DATATYPE stateDataType = getVariableType(defaultval);
                m_pVariables->insert(std::make_pair(statename, StateSpace()));
                StateSpace& evaluatorSpace = m_pVariables->at(statename);
                evaluatorSpace.set_agent_id(_agent_id);
                evaluatorSpace.set_var_update_callback_func(std::bind(&AgentSpaceManager::var_update_callback, this, std::placeholders::_1));
                evaluatorSpace.setParamDataType(statename, stateDataType);
                if (pInstagentVariable)
                {
                    pInstagentVariable->set_statespace(&evaluatorSpace);
                }
                bool bUpdateNewValue = evaluatorSpace.update_variable(defaultval);
            }
            else
            {
                itor->second.update_variable(defaultval);
            }
        }
    }
    bool is_contains_variable(const std::string& statename);
    std::optional<std::reference_wrapper<StateSpace>> getVariable(const std::string& statename);

    template<class T>
    bool updateVariable(const std::string& statename, const T& setval)
    {
        auto pStateEvaluatorSpace = getVariable(statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().update_variable(setval);
        }
        return false;
    }

    template<class T>
    std::optional<std::reference_wrapper<T>> getVariable(const std::string& statename)
    {
        auto pStateEvaluatorSpace = getVariable(statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().get_variable<T>();
        }
        return std::nullopt;
    };

    void updateVariableValid();
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    template<class T>
    void createWps(const std::string&statename, const T& defaultval, iagnt::AgentIdType _agent_id)
    {
        if (m_pWps)
        {
            //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
            auto itor = m_pWps->find(statename);
            if (itor == m_pWps->end())
            {
                E_DATATYPE stateDataType = getVariableType(defaultval);
                m_pWps->insert(std::make_pair(statename, StateSpace()));
                StateSpace& evaluatorSpace = m_pWps->at(statename);
                evaluatorSpace.set_agent_id(_agent_id);
                //evaluatorSpace.set_var_update_callback_func(std::bind(&AgentSpaceManager::var_update_callback, this, std::placeholders::_1));
                evaluatorSpace.setParamDataType(statename, stateDataType);
                bool bUpdateNewValue = evaluatorSpace.update_variable(defaultval);
            }
            else
            {
                itor->second.update_variable(defaultval);
            }
        }
    }
    bool is_contains_Wps(const std::string& statename);
    std::optional<std::reference_wrapper<StateSpace>> getWps(const std::string&statename);

    template<class T>
    bool updateWps(const std::string&statename, const T& setval)
    {
        auto pStateEvaluatorSpace = getWps(statename);
        if(pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().update_variable(setval);
        }
        return false;
    }

    template<class T>
    std::optional<std::reference_wrapper<T>> getWps(const std::string& statename)
    {
        auto pStateEvaluatorSpace = getWps(statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().get_variable<T>();
        }
        return std::nullopt;
    };

    void updateWpsValid();
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    template<class T>
    void createActionsVariable(const std::string& actionname,const std::string& statename, const T& defaultval, iagnt::AgentIdType _agent_id, iagnt::InstagentOneVariableDef* vardef=nullptr)
    {
        if (m_pActionsVariables)
        {
            //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
            if (m_pActionsVariables->find(actionname) == m_pActionsVariables->end())
            {
                m_pActionsVariables->insert(std::make_pair(actionname, DATATYPE_MAP_S2STATE()));
            }
            DATATYPE_MAP_S2STATE& map_s2state = m_pActionsVariables->at(actionname);
            auto itor = map_s2state.find(statename);
            if (map_s2state.find(statename) == map_s2state.end())
            {
                E_DATATYPE stateDataType = getVariableType(defaultval);
                map_s2state.insert(std::make_pair(statename, StateSpace()));

                StateSpace &evaluatorSpace = map_s2state.at(statename);
                evaluatorSpace.set_agent_id(_agent_id);
                evaluatorSpace.setParamDataType(statename, stateDataType);
#if 0
                if (vardef)
                {
                    //evaluatorSpace.set_var_update_callback_func(std::bind(&AgentSpaceManager::var_update_callback, this, std::placeholders::_1));
                }
#endif
                bool bUpdateNewValue = evaluatorSpace.update_variable(defaultval);
            }
            else
            {
                itor->second.update_variable(defaultval);
            }
        }
    }
    

    bool is_contains_ActionsVariable(const std::string& actionname, const std::string& statename);
    std::optional<std::reference_wrapper<StateSpace>> getActionsVariable(const std::string& actionname, const std::string& statename);

    template<class T>
    bool updateActionsVariable(const std::string& actionname, const std::string& statename, const T& setval)
    {
        auto pStateEvaluatorSpace = getActionsVariable(actionname,statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().update_variable(setval);
        }
        return false;
    }

    template<class T>
    std::optional<std::reference_wrapper<T>> getActionsVariable(const std::string& actionname, const std::string& statename)
    {
        auto pStateEvaluatorSpace = getActionsVariable(actionname,statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().get_variable<T>();
        }
        return std::nullopt;
    };

    void updateActionsVariableValid(const std::string& actionname);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    template<class T>
    void createPoisVariable(const std::string& actionname, const std::string& statename, const T& defaultval, iagnt::AgentIdType _agent_id, iagnt::InstagentOneVariableDef* vardef = nullptr)
    {
        if (m_pPoisVariables)
        {
            //QWriteLocker locker(&m_EvaluatorSpaceRefList_mutex);
            if (m_pPoisVariables->find(actionname) == m_pPoisVariables->end())
            {
                m_pPoisVariables->insert(std::make_pair(actionname, DATATYPE_MAP_S2STATE()));
            }
            DATATYPE_MAP_S2STATE& map_s2state = m_pPoisVariables->at(actionname);
            auto itor = map_s2state.find(statename);
            if (map_s2state.find(statename) == map_s2state.end())
            {
                E_DATATYPE stateDataType = getVariableType(defaultval);
                map_s2state.insert(std::make_pair(statename, StateSpace()));

                StateSpace& evaluatorSpace = map_s2state.at(statename);
                evaluatorSpace.set_agent_id(_agent_id);
                evaluatorSpace.setParamDataType(statename, stateDataType);
#if 0
                if (vardef)
                {
                    //evaluatorSpace.set_var_update_callback_func(std::bind(&AgentSpaceManager::var_update_callback, this, std::placeholders::_1));
                }
#endif
                bool bUpdateNewValue = evaluatorSpace.update_variable(defaultval);
            }
            else
            {
                itor->second.update_variable(defaultval);
            }
        }
    }


    bool is_contains_PoisVariable(const std::string& actionname, const std::string& statename);
    std::optional<std::reference_wrapper<StateSpace>> getPoisVariable(const std::string& actionname, const std::string& statename);

    template<class T>
    bool updatePoisVariable(const std::string& actionname, const std::string& statename, const T& setval)
    {
        auto pStateEvaluatorSpace = getPoisVariable(actionname, statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().update_variable(setval);
        }
        return false;
    }

    template<class T>
    std::optional<std::reference_wrapper<T>> getPoisVariable(const std::string& actionname, const std::string& statename)
    {
        auto pStateEvaluatorSpace = getPoisVariable(actionname, statename);
        if (pStateEvaluatorSpace.has_value())
        {
            return pStateEvaluatorSpace.value().get().get_variable<T>();
        }
        return std::nullopt;
    };

    void updatePoisVariableValid(const std::string& actionname);
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


    void var_update_callback(const QString& var_name);
    void set_var_update_callback_func(StateSpace::variables_update_trigger_callback _var_update_trigger_callback);
private:

    StateSpace::variables_update_trigger_callback m_var_update_callback_func;

public:
    //QReadWriteLock m_EvaluatorSpaceRefList_mutex;
    DATATYPE_MAP_S2STATE* m_pVariables;
    DATATYPE_MAP_S2STATE* m_pWps;
    DATATYPE_MAP_S2MSTATE* m_pActionsVariables;
    DATATYPE_MAP_S2MSTATE* m_pPoisVariables;

};
}
#endif // STATEEVALUATORSPACE_H
