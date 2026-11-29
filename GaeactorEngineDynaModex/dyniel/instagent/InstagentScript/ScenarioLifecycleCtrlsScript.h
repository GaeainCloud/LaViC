#ifndef SCENARIOLIFECYCLECTRLSSCRIPT_H
#define SCENARIOLIFECYCLECTRLSSCRIPT_H

#include <QObject>
#include "InstagentGlobals.h"
#include "InstagentScriptBase.h"
#include <QJsonObject>

#include "InstagentVariablePool.h"

#include "instagent_export_globals.h"


namespace VariablesSpace {
    class AgentHandleProcessor;

};
namespace iagnt {
class Instagent;
class I18nLabel;
class InstagentVariableDefs;
class ScriptEngineMIMO;
class StateEvaluatorSpaceManager;
class INSTAGENT_EXPORT ScenarioLifecycleCtrlsScript : public InstagentScriptBase
{
    Q_OBJECT
public:
    explicit ScenarioLifecycleCtrlsScript(iagnt::Instagent* agent,
                                          QObject *parent);
    virtual ~ScenarioLifecycleCtrlsScript();
    void reset();

    virtual void init(const QString& expression = QString());

    virtual bool engage(iagnt::Instagent* agent,
                        QStringList &error);

    virtual void reevaluate();

    void set_script_name(const std::string& name);
    void initScript();

    void deal_agent_update_script_content(const QJsonObject& obj);
    void get_script_content(std::string& validexpression, bool &scriptActivated);

    QStringList criterionKeywords() const;
    std::unordered_map<QString,bool> get_criterionKeywords_status() const;

    bool criterion(const QString & criterionKeyword);

    bool get_space_vale_to_script(const QString &spacename);

    void update_variable_value(const QString& varkeyword, const double value, bool bCreateBind = true);
    void update_variable_value(const QString& varkeyword, const QString& value, bool bCreateBind = true);

    void appendCriterions(const QString & criterionKeyword,
                          const QString & criterionType,
                          const QStringList & criterionVariables,
                          const QString & criterionExpr);

    void updateCriterions(const QString& criterionKeyword, const QString& criterionExpr,bool scriptActivated = true);
    void getCriterions(const QString& criterionKeyword, QString& criterionExpr, bool& scriptActivated);
    bool init_expression(const QString& expression);
    bool init_default_value();
    void registerVarScript();
    bool deal_evaluate();
private:
    void bind_space_to_script(const QString& spacename);

    void update_agent_variable_value();
    void expr_evaluate();


private:

    struct tagCriterions{
        QString criterionType_;
        struct tagCriterionsVar
        {
            iagnt::AgentVardefType varType_;
        };
        std::unordered_map<QString, tagCriterionsVar> criterionVariables_;
        QString criterionExpr_;
        bool scriptActivated = true;
        bool bResult;
    };
    std::unordered_map<QString, tagCriterions> m_criterions;

    iagnt::Instagent* m_agent;
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    StateEvaluatorSpaceManager * m_pStateEvaluatorSpaceManager;

    ExprtkScriptFunctionPool *m_pExprtkScriptFunctionPool;
#endif

    std::shared_ptr<VariablesSpace::AgentHandleProcessor> m_pAgentHandleProcessor;
    iagnt::ScriptEngineIdType m_script_id = 12345678;
    std::string m_scriptName = "ScenarioLifecycleCtrlsScript";

    bool m_exprtk_status;
};

}


#endif // INSTAGENTAXNSCRIPT_H
