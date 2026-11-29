#ifndef INSTAGENTVARIABLEPOOL_H
#define INSTAGENTVARIABLEPOOL_H
#include "instagent_export_globals.h"

#include <QObject>
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>
#include <QReadWriteLock>
#include "InstagentVariable.h"

#include "InstagentVariables.h"
#include "StateEvaluatorSpace.h"
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

namespace iagnt {

class Instagent;
class InstagentOneVariableDef;
class InstagentVariableDefs;
class INSTAGENT_EXPORT InstagentVariablePool : public QObject
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:

    typedef std::function<void (const QString &var_name)> var_update_trigger_callback;

    explicit InstagentVariablePool(InstagentVariableDefs * vardefs, QObject *parent);
    virtual ~InstagentVariablePool();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    void clear_resource();

public:

    virtual bool has_var(const QString& var);
    /**
     * @brief insert_var
     * 如果参数存在，此时注意由调用者来释放var
     * @param var
     * @return
     */
    virtual bool insert_var(InstagentVariable* var);
    //    virtual InstagentVariable* get_var(const QString& var);
    virtual void reset_var(InstagentOneVariableDef* vardef);

    AgentVardefType varType(const QString &var_name);
    void setVarType(const QString &var_name,const AgentVardefType &newVarType);

    ////////////////////////////////////////////////////////////////////////////////////
    bool getUpdateStatus(const QString &var_name);
    void setUpdateStatus(const QString &var_name,bool bUpdate);

    void set_data_updatestatus_new(const QString &var_name);
    void set_data_updatestatus_old(const QString &var_name);

    ////////////////////////////////////////////////////////////////////
    template<class T>
    bool get_var_data(const QString &var_name,T&value,const QJsonArray& extras = QJsonArray())
    {
        QReadLocker locker(m_data_pool_mutex);

        InstagentVariable* pInstagentVariable = nullptr;
        if (this->data_pool_.contains(var_name))
        {
            pInstagentVariable = this->data_pool_.value(var_name);
        }

        if(nullptr == pInstagentVariable)
        {
            return false;
        }

        if((std::is_same<T,bool>::value)  ||
            (std::is_same<T,int64_t>::value) ||
            (std::is_same<T,uint64_t>::value)||
            (std::is_same<T,int32_t>::value)||
            (std::is_same<T,uint32_t>::value))
        {
            pInstagentVariable->get_data(value,extras);
        }
        else if(std::is_same<T,double>::value)
        {
            pInstagentVariable->get_data(value,extras);
        }
        else if(std::is_same<T,QByteArray>::value)
        {
            pInstagentVariable->get_data(value,extras);
        }
        else if(std::is_same<T,QString>::value)
        {
            pInstagentVariable->get_data(value,extras);
        }
        else if(std::is_same<T,QStringList>::value)
        {
            pInstagentVariable->get_data(value,extras);
        }
        else if(std::is_same<T,POSITION_TYPE_REF_EX>::value)
        {
            pInstagentVariable->get_data(value, extras);
        }
        else if(std::is_same<T,LOCATION_TYPE_REF_EX>::value)
        {
            pInstagentVariable->get_data(value, extras);
        }
        else if(std::is_same<T,QList<WAYPOINT_TYPE_REF_EX>>::value)
        {
            pInstagentVariable->get_data(value, extras);
        }

        return true;
    };

    bool get_var_data_string(const QString &var_name,QString& value,const QJsonArray& extras = QJsonArray());
    bool get_var_data_stringlist(const QString &var_name,QStringList& value,const QJsonArray& extras = QJsonArray());
    bool get_var_data_position(const QString &var_name,double& x, double& y, double& z, double &sim_timestamp, const QJsonArray& extras = QJsonArray());
    bool get_var_data_location(const QString &var_name,double& lon, double& lat, double& hgt, int& ref, double &sim_timestamp, const QJsonArray& extras = QJsonArray());
    ////////////////////////////////////////////////////////////////////
    template<class T>
    bool set_var_data(const QString &var_name, const T& value)
    {
        bool bUpdateNewValue = false;
        {
            InstagentVariable* pInstagentVariable = nullptr;
            {
                QWriteLocker locker(m_data_pool_mutex);
                if (this->data_pool_.contains(var_name))
                {
                    pInstagentVariable = this->data_pool_.value(var_name);
                }

                if (nullptr == pInstagentVariable)
                {
                    return bUpdateNewValue;
                }
            }

            if((std::is_same<T,bool>::value)  ||
                (std::is_same<T,int64_t>::value) ||
                (std::is_same<T,uint64_t>::value)||
                (std::is_same<T,int32_t>::value)||
                (std::is_same<T,uint32_t>::value))
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,double>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,QByteArray>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,QString>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,QStringList>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,POSITION_TYPE_REF_EX>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,LOCATION_TYPE_REF_EX>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
            else if(std::is_same<T,QList<WAYPOINT_TYPE_REF_EX>>::value)
            {
                bUpdateNewValue = pInstagentVariable->set_data(value);
            }
        }

        if(bUpdateNewValue)
        {
            trigger_var_update_callback(var_name);
        }
        return bUpdateNewValue;
    };
    bool set_var_data_raw(const QString &var_name,const QJsonArray& value);
    bool set_var_data_position(const QString &var_name,const double& x, const double& y, const double& z, const double& sim_timestamp, const QJsonArray& extras = QJsonArray());
    bool set_var_data_location(const QString &var_name,const double& lon, const double& lat, const double& hgt,const int& ref, const double& sim_timestamp, const QJsonArray& extras = QJsonArray());
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    bool set_var_data_stringlist_item(const QString &var_name,const int32_t& index, const QString& value);
    bool set_var_data_stringlist_item_insert(const QString &var_name,const int32_t& index, const QString& value);
    bool set_var_data_stringlist_item_remove(const QString &var_name,const int32_t& index);
    bool set_var_data_waypoints_item(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_var_data_waypoints_item_insert(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_var_data_waypoints_item_remove(const QString &var_name,const int32_t& index);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    bool get_var_data_stringlist_item(const QString &var_name,const int32_t& index, QString& value);
    bool get_var_data_waypoints_item(const QString &var_name,const int32_t& index, WAYPOINT_TYPE_REF_EX& value);
    int32_t get_var_data_stringlist_size(const QString &var_name);
    int32_t get_var_data_waypoints_size(const QString &var_name);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    void append_var_update_callback_func_list(var_update_trigger_callback _var_update_trigger_callback);
    void remove_var_update_callback_func_list(var_update_trigger_callback _var_update_trigger_callback);

    void trigger_var_update_callback(const QString &var_name);


protected:

    InstagentVariableDefs * vardefs_ = nullptr;

    QReadWriteLock *m_data_pool_mutex;
    QStringList varkeywords_;
    QHash<QString, InstagentVariable*> data_pool_;

    QReadWriteLock m_var_update_callback_func_list_mutex;
    std::list<var_update_trigger_callback> m_var_update_callback_func_list;
};

}



#endif // INSTAGENTVARIABLEPOOL_H
