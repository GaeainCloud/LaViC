#ifndef INSTAGENTAXNSCRIPT_H
#define INSTAGENTAXNSCRIPT_H

#include <QObject>
#include "InstagentGlobals.h"
#include "InstagentScriptBase.h"
#include <QJsonObject>
#include <QReadWriteLock>
#include <QJsonArray>

#include "InstagentVariable.h"
#include "InstagentVariables.h"
#include "StateEvaluatorSpace.h"
#include "instagent_export_globals.h"
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

//#define EVALUATE_SCRIPT_BY_CHAISCRIPT  (2)
namespace iagnt {

class I18nLabel;
class InstagentVariableDefs;
class InstagentVariable;
class ScriptEngineMIMO;
class StateEvaluatorSpaceManager;
class INSTAGENT_EXPORT InstagentAxnScript : public InstagentScriptBase
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    
    Q_OBJECT
public:
    explicit InstagentAxnScript(QObject *parent);
    virtual ~InstagentAxnScript();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    virtual void init(const QString& expression = QString());

    virtual bool engage(iagnt::Instagent* agent,
                        QStringList &error);

    virtual void reevaluate();

    bool axnActivated() const;

    QString axnKeyword() const;

    QStringList scriptTalk() const;
    void setScriptTalk(const QStringList &newScriptTalk);

    void update_vardef_defaults();
    void update_variables(const QJsonObject& varjson);


    int axnRunningPlan() const;

    QString actionTypeOODA() const;

    bool bExcute() const;

    QString expression();

    InstagentVariableDefs* vardefs();
    ////////////////////////////////////////////////////////////////////

    template<class T>
    bool get_var_data(const QString &var_name,T&value,const QJsonArray& extras = QJsonArray())
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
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
#endif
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
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        {
            QWriteLocker locker(m_data_pool_mutex);

            InstagentVariable* pInstagentVariable = nullptr;
            if (this->data_pool_.contains(var_name))
            {
                pInstagentVariable = this->data_pool_.value(var_name);
            }

            if(nullptr == pInstagentVariable)
            {
                return bUpdateNewValue;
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

//        if(bUpdateNewValue)
//        {
//            trigger_var_update_callback(var_name);
//        }
#endif
        return bUpdateNewValue;
    };
    bool set_var_data_raw(const QString &var_name,const QJsonArray& value);
    bool set_var_data_position(const QString &var_name,const double& x, const double& y, const double& z, const double& sim_timestamp, const QJsonArray& extras = QJsonArray());
    bool set_var_data_location(const QString &var_name,const double& lon, const double& lat, const double& hgt,const int& ref, const double& sim_timestamp, const QJsonArray& extras = QJsonArray());

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    bool get_var_data(const QString &var_name, QStringList& value);
    bool get_var_data(const QString &var_name, QList<WAYPOINT_TYPE_REF_EX>& value);

    bool set_var_data(const QString &var_name, const QStringList& value);
    bool set_var_data(const QString &var_name, const QList<WAYPOINT_TYPE_REF_EX>& value);

    bool set_var_data_stringlist_item(const QString &var_name,const int32_t& index, const QString& value);
    bool set_var_data_stringlist_item_insert(const QString &var_name,const int32_t& index, const QString& value);
    bool set_var_data_stringlist_item_remove(const QString &var_name,const int32_t& index);
    bool set_var_data_waypoints_item(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_var_data_waypoints_item_insert(const QString &var_name,const int32_t& index, const WAYPOINT_TYPE_REF_EX& value);
    bool set_var_data_waypoints_item_remove(const QString &var_name,const int32_t& index);
    bool get_var_data_stringlist_item(const QString &var_name,const int32_t& index, QString& value);
    bool get_var_data_waypoints_item(const QString &var_name,const int32_t& index, WAYPOINT_TYPE_REF_EX& value);
    int32_t get_var_data_stringlist_size(const QString &var_name);
    int32_t get_var_data_waypoints_size(const QString &var_name);
private:

    bool has_var(const QString &var);

    bool insert_var(InstagentVariable *var);

    void clear_resource();
private:

    int axnVersion_ = 1;
    QString axnKeyword_;
    QString axnName_;
    QString axnNameI18n_;
    QString axnIcon_;
    bool axnActivated_;
    int axnRunningPlan_ = 0;
    QString actionTypeOODA_;
    I18nLabel* i18Label_ = nullptr;

    InstagentVariableDefs* vardefs_;
    QStringList axnExpression_;


    /**
     * @brief wpsTalk_
     */
    QStringList scriptTalk_;

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadWriteLock *m_pStateEvaluatorSpaceManager_mutex;
    StateEvaluatorSpaceManager * m_pStateEvaluatorSpaceManager;
#endif
    std::atomic_bool m_bExcute;
    QReadWriteLock * m_action_mutex;


#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadWriteLock *m_data_pool_mutex;
    QHash<QString, InstagentVariable*> data_pool_;
#endif
};

}


#endif // INSTAGENTAXNSCRIPT_H
