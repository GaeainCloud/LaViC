#ifndef INSTAGENTSCRIPTBASE_H
#define INSTAGENTSCRIPTBASE_H

#include <QObject>
#include "InstagentGlobals.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "ScriptEngineInterf.h"
#include "exprtk.hpp"
#endif

#include "instagent_export_globals.h"

namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

namespace iagnt {
class Instagent;
class ExprtkScriptFunctionPool;
class ScriptEngineMIMO;
class INSTAGENT_EXPORT InstagentScriptBase : public QObject
{
    Q_OBJECT
public:
    typedef std::function<void(iagnt::ScriptEngineIdType, iagnt::InstagentScriptBase*)> reevaluate_callback;
    enum E_EVALUATE_SCRIPT_TYPE
    {
        E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK = 1,
        E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT=2
    };
    explicit InstagentScriptBase(QObject *parent);
    virtual ~InstagentScriptBase();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    virtual void init(const QString& expression = QString()) = 0;

    virtual bool engage(iagnt::Instagent* agent,
                        QStringList &error) = 0;

    virtual void reevaluate() = 0;

    static void set_script_version(E_EVALUATE_SCRIPT_TYPE version);
    static E_EVALUATE_SCRIPT_TYPE get_script_version();

    void set_agent_script(VariablesSpace::AgentScript* _AgentScript);
    void set_agent_handle(VariablesSpace::AgentHandle* _AgentHandle);
    

    void set_reevaluate_callback(reevaluate_callback _reevaluate_callback);

    ScriptEngineIdType script_id() const;

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    template<class T>
    void insert_variable_by_default(const QString &var_name, T*& ptr)
    {
        this->script_->add_variable_qstring(var_name, ptr);
    }

    void insert_positionvariable_by_default(const QString &var_name, POSITION_TYPE*& ptr)
    {
        this->script_->add_positionvariable_qstring(var_name, ptr);
    }

    void insert_locationvariable_by_default(const QString &var_name, LOCATION_TYPE*& ptr)
    {
        this->script_->add_locationvariable_qstring(var_name, ptr);
    }

    void insert_waypointitemvariable_by_default(const QString &var_name_index, WAYPOINT_TYPE*& ptr)
    {
        this->script_->add_waypointvariable_qstring(var_name_index, ptr);
    }

    template<class T>
    void remove_variable_by_default(const QString &var_name, T*& ptr)
    {
        this->script_->remove_variable_qstring(var_name, ptr);
    }

    void remove_positionvariable_by_default(const QString &var_name, POSITION_TYPE*& ptr)
    {
        this->script_->remove_positionvariable_qstring(var_name, ptr);
    }

    void remove_locationvariable_by_default(const QString &var_name, LOCATION_TYPE*& ptr)
    {
        this->script_->remove_locationvariable_qstring(var_name, ptr);
    }

    void remove_waypointitemvariable_by_default(const QString &var_name_index, WAYPOINT_TYPE*& ptr)
    {
        this->script_->remove_waypointvariable_qstring(var_name_index, ptr);
    }



    void add_function_ptr(ExprtkScriptFunctionPool * ptr)
    {
        this->script_->add_function_ptr(ptr);
    }
#endif


    bool well_engaged() const;
    void set_well_engaged(bool new_well_engaged);

protected:
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    ScriptEngineInterf *script() const;
#endif

private:

    ScriptEngineIdType script_id_;

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    ScriptEngineInterf* script_ = nullptr;
#endif

    /**
     * @brief scriptLang_
     * 0 - GaeaScript
     * 1 - Lua
     * 2 - Python
     * 3 - ...
     */
    int script_lang_ = 0;

    /**
     * @brief well_engaged_
     * 表达式是否经过了检查无误可以进行计算
     */
    bool well_engaged_ = false;
protected:
    reevaluate_callback m_reevaluate_callback;

    static E_EVALUATE_SCRIPT_TYPE m_script_version;


    VariablesSpace::AgentScript* m_AgentScript;
    VariablesSpace::AgentHandle* m_AgentHandle;

};
}

#endif // INSTAGENTSCRIPTBASE_H
