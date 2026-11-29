#ifndef INSTAGENTVARIABLE_H
#define INSTAGENTVARIABLE_H
#include "instagent_export_globals.h"

#include <QObject>
#include <QJsonArray>
#include <atomic>
#include <QReadWriteLock>
#include "StateEvaluatorSpace.h"
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
    class StateSpace;
};
namespace iagnt {

class Instagent;
class VariableDecoratorBase;
class InstagentOneVariableDef;
class INSTAGENT_EXPORT InstagentVariable : public QObject
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    explicit InstagentVariable(InstagentOneVariableDef* vardef,
                               QObject *parent);

    void from_json(const QJsonObject &jo);
    void to_json(QJsonObject& jo);

    InstagentOneVariableDef *vardef() const;

    void set_agent_handle(VariablesSpace::AgentHandle* _AgentHandle);
    void set_statespace(VariablesSpace::StateSpace* _pStateSpace);
    ////////////////////////////////////////////////////////////////////////////////////
    bool getUpdateStatus() const;
    void setUpdateStatus(bool bUpdate);

    void set_data_updatestatus_new();
    void set_data_updatestatus_old();
    ////////////////////////////////////////////////////////////////////////////////////
    bool set_data(const double& data);
    bool set_data(const int& data);
    bool set_data(const QString& data);
    bool set_data(const QStringList& data);
    bool set_data(const QByteArray& data);
    bool set_data(const POSITION_TYPE_REF_EX& position);
    bool set_data(const LOCATION_TYPE_REF_EX& location);
    bool set_data(const QList<WAYPOINT_TYPE_REF_EX>& data);

    bool set_raw_data(const QJsonArray& raw_data);
    ////////////////////////////////////////////////////////////////////////////////////

    void get_data(double& data,const QJsonArray& extras = QJsonArray());
    void get_data(int& data,const QJsonArray& extras = QJsonArray());
    void get_data(QString& data,const QJsonArray& extras = QJsonArray());
    void get_data(QStringList& data,const QJsonArray& extras = QJsonArray());
    void get_data(QByteArray& data,const QJsonArray& extras = QJsonArray());
    void get_data(POSITION_TYPE_REF_EX& position,const QJsonArray& extras = QJsonArray());
    void get_data(LOCATION_TYPE_REF_EX& location,const QJsonArray& extras = QJsonArray());
    void get_data(QList<WAYPOINT_TYPE_REF_EX>& data,const QJsonArray& extras = QJsonArray());


    void get_raw_data(QJsonArray& raw_data,const QJsonArray& extras = QJsonArray());

    ////////////////////////////////////////////////////////////////////////////////////
    bool set_data_stringlist_item(const int32_t& index, const QString& value);
    bool set_data_stringlist_item_insert(const QString &var_name,const int32_t& index, const QString& value);
    bool set_data_stringlist_item_remove(const int32_t& index);
    bool set_data_waypoints_item(const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_data_waypoints_item_insert(const QString &var_name, const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_data_waypoints_item_remove(const int32_t& index);
    bool get_data_stringlist_item(const int32_t& index, QString& value);
    bool get_data_waypoints_item(const int32_t& index, WAYPOINT_TYPE_REF_EX& value);
    int32_t get_data_stringlist_size();
    int32_t get_data_waypoints_size();

    void init_decorator(Instagent* agent, QString bind_key);
    bool require_decorator();

private:

    void data_decorator_read(const QJsonArray& extras);

private:

    void purge();


#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    template<class T>
    std::tuple<QString, StateEvaluatorSpace*,EVALUATOR_SPACE_PTR, bool> createSpaces(const QString &statename, const T& defaultval)
    {
        iagnt::E_SPACE_DATATYPE stateDataType;
        bool force_unsigned = false;
        if(std::is_floating_point<T>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,double>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,float>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_NUMBER;
        }
        else if(std::is_same<T,bool>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_BOOL;
        }
        else if(std::is_same<T,std::string>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_STRING;
        }
        else if(std::is_same<T,QByteArray>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_BYTES;
        }
        else if(std::is_same<T,POSITION_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_POSITION;
        }
        else if(std::is_same<T,LOCATION_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_LOCATION;
        }
        else if(std::is_same<T,WAYPOINT_TYPE>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_WAYPOINT;
        }
        else if(std::is_same<T,uint8_t>::value ||
                 std::is_same<T,int8_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER8;
        }
        else if(std::is_same<T,uint16_t>::value ||
                 std::is_same<T,int16_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER16;
        }
        else if(std::is_same<T,uint32_t>::value ||
                 std::is_same<T,int32_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER32;
        }
        else if(std::is_same<T,uint64_t>::value ||
                 std::is_same<T,int64_t>::value)
        {
            stateDataType = iagnt::E_SPACE_DATATYPE_INTEGER64;
        }

        if(std::is_unsigned<T>::value)
        {
            force_unsigned = true;
        }
        else if(std::is_signed<T>::value)
        {
            force_unsigned = false;
        }


        StateEvaluatorSpace * pEvaluatorSpacePtr = nullptr;
        pEvaluatorSpacePtr = new StateEvaluatorSpace();
        if(pEvaluatorSpacePtr)
        {
            pEvaluatorSpacePtr->setKernelStateDataType(statename, stateDataType, force_unsigned);
            bool bUpdateNewValue = pEvaluatorSpacePtr->update_variable(defaultval);
        }
        EVALUATOR_SPACE_PTR ptr = pEvaluatorSpacePtr->getSpacePtr();
        return std::make_tuple(statename, pEvaluatorSpacePtr, ptr, true);
    }
#endif
private:

    InstagentOneVariableDef* vardef_;

    /**
     * @brief decorator_
     * 修饰变量定义
     */
    VariableDecoratorBase* decorator_ = nullptr;

    /**
     * @brief data_
     * 原始状态数据
     *
     */
    QReadWriteLock data_mtx_rw_;

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QList<std::tuple<QString, StateEvaluatorSpace*,EVALUATOR_SPACE_PTR, bool>> data_;
#endif
    QString m_varkeyword;
    QJsonArray m_varData;

    VariablesSpace::AgentHandle* m_pAgentHandle;
    VariablesSpace::StateSpace* m_pStateSpace;
};

}

#endif // INSTAGENTVARIABLE_H
