#include "ScenarioLifecycleCtrlsScript.h"
#include "InstagentVariables.h"
#include "I18nLabel.h"
#include "InstagentCommon.h"
#include "Instagent.h"
#include "GengineCommon.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif
#include "script/AgentHandle.h"

namespace iagnt {
ScenarioLifecycleCtrlsScript::ScenarioLifecycleCtrlsScript(iagnt::Instagent *agent,
                                                           QObject *parent)
    : InstagentScriptBase(parent)
    , m_agent(agent)
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    , m_pStateEvaluatorSpaceManager(nullptr)
    , m_pExprtkScriptFunctionPool(nullptr)
#endif
    , m_exprtk_status(false)
{    
    InstagentScriptKeys c;
    QJsonObject jo;
    jo.insert(c.key_scriptLang,0);
    jo.insert(c.key_scriptId,QString::number(gng::GengineCommon::generate_random_positive_uint64()));
    InstagentScriptBase::from_json(jo);
}

ScenarioLifecycleCtrlsScript::~ScenarioLifecycleCtrlsScript()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->script()->reset();
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
    m_criterions.clear();


    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->deleteLater();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pAgentHandleProcessor)
        {
            m_pAgentHandleProcessor->get_pAgentHandle()->reset();
        }
    }
    break;
    default:
        break;
    }
    m_exprtk_status = false;
}

void ScenarioLifecycleCtrlsScript::reset()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->script()->reset();
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
    m_criterions.clear();

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (m_pStateEvaluatorSpaceManager)
        {
            m_pStateEvaluatorSpaceManager->clear();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_pAgentHandleProcessor)
        {
            m_pAgentHandleProcessor->get_pAgentHandle()->reset();
        }
    }
    break;
    default:
        break;
    }
    m_exprtk_status = false;
}


void ScenarioLifecycleCtrlsScript::get_script_content(std::string& validexpression, bool& scriptActivated)
{
    if (m_AgentScript)
    {
        VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
        auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, m_script_id);
        if (pscript.has_value() && pscript.value())
        {
            validexpression = pscript.value()->expression();
            scriptActivated = pscript.value()->script_activated();
        }
    }
}

void ScenarioLifecycleCtrlsScript::deal_agent_update_script_content(const QJsonObject& obj)
{
    bool scriptActivated = obj.value("scriptActivated").toBool();
    if (m_AgentScript)
    {
        auto scriptContent = obj.value("scriptContent").toArray();
        QString validexpression;
        if (!scriptContent.empty())
        {
            validexpression = scriptContent.at(0).toString();
        }
        if (validexpression.isEmpty())
        {
            scriptActivated = false;
        }

        std::cout << " update enteringCriterions_" << obj.value("scriptId").toString().toStdString() << " " << scriptActivated << " " << validexpression.toStdString() << std::endl;
        VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
        m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptActived(_eScriptType, m_script_id, scriptActivated);
        m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptExpression(_eScriptType, m_script_id, std::move(validexpression.toStdString()));
    }
}

void ScenarioLifecycleCtrlsScript::init(const QString &expression)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->script()->set_expression(expression);
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentScript)
        {
            VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
            m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptActived(_eScriptType, m_script_id, true);
            m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptExpression(_eScriptType, m_script_id, std::move(expression.toStdString()));
        }
    }
    break;
    default:
        break;
    }
}

bool ScenarioLifecycleCtrlsScript::engage(Instagent *agent,QStringList &error)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        const auto good = this->script()->engage(error);
        set_well_engaged(good);
        return good;
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        this->registerVarScript();
        set_well_engaged(true);
        return true;
    }
    break;
    default:
        break;
    }
    return false;
}
void ScenarioLifecycleCtrlsScript::set_script_name(const std::string& name)
{
    m_scriptName = name;
}
void ScenarioLifecycleCtrlsScript::initScript()
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (m_pStateEvaluatorSpaceManager == nullptr)
        {
            m_pStateEvaluatorSpaceManager = new StateEvaluatorSpaceManager(nullptr);
        }
        m_pExprtkScriptFunctionPool = nullptr;
        if (m_agent)
        {
            m_pExprtkScriptFunctionPool = m_agent->exprtkScriptFunctionPool();
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        m_pAgentHandleProcessor = std::make_shared<VariablesSpace::AgentHandleProcessor>();

        set_agent_script(m_pAgentHandleProcessor->get_pAgentScript().get());
        set_agent_handle(m_pAgentHandleProcessor->get_pAgentHandle().get());

        if (m_AgentScript)
        {
            std::string script_Expression = "";
            m_script_id = gng::GengineCommon::generate_random_positive_uint64();
            bool _activated = true;
            iagnt::InstagentScriptBase* pInstagentScriptBase = this;
            VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
            iagnt::AgentIdType _agent_id = 0;
            if(m_agent)
            {
                _agent_id = m_agent->agentId();
            }
            m_AgentScript->createChaiScript(_agent_id,m_script_id, m_scriptName, script_Expression, _activated, pInstagentScriptBase, _eScriptType);
        }
        if (m_pAgentHandleProcessor)
        {
            m_pAgentHandleProcessor->initScenariolife();
        }
    }
    break;
    default:
        break;
    }
}

void ScenarioLifecycleCtrlsScript::reevaluate()
{
    if (well_engaged()) {
        switch (InstagentScriptBase::get_script_version())
        {
        case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
        {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
            this->script()->evaluate();
#endif
        }
        break;
        case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
        {
            if (m_AgentScript)
            {
                VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
                auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, m_script_id);
                if (pscript.has_value() && pscript.value() && pscript.value()->script_activated())
                {
                    pscript.value()->Evaluate();
                }
            }
        }
        break;
        default:
            break;
        }
    }
}

QStringList ScenarioLifecycleCtrlsScript::criterionKeywords() const
{
    QStringList criterionKeywords_;

    for(auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
    {
        criterionKeywords_.push_back(itor->first);
    }
    return criterionKeywords_;
}

std::unordered_map<QString, bool> ScenarioLifecycleCtrlsScript::get_criterionKeywords_status() const
{
    std::unordered_map<QString, bool> ret;
    for(auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
    {
        ret.insert(std::make_pair(itor->first, itor->second.bResult));
    }
    return ret;
}

bool ScenarioLifecycleCtrlsScript::criterion(const QString &criterionKeyword)
{
    if(m_criterions.find(criterionKeyword) != m_criterions.end())
    {
        return m_criterions.at(criterionKeyword).bResult;
    }
    return false;
}


void ScenarioLifecycleCtrlsScript::update_variable_value(const QString &varkeyword, const double value, bool bCreateBind)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        auto createSpaces = [&](const QString& spacename) {
            StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
            if (!pStateEvaluatorSpace)
            {
                double defaultval = 0.0;
                m_pStateEvaluatorSpaceManager->createSpaces(spacename, defaultval);
            }
        };
        if (bCreateBind)
        {
            createSpaces(varkeyword);
            bind_space_to_script(varkeyword);
        }
        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, value);
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentHandle)
        {
            VariablesSpace::DATATYPE_NUMERICAL defaultval = value;
            m_AgentHandle->m_AgentSpaceManager.createVariable(varkeyword.toStdString(), defaultval,0);
        }
    }
    break;
    default:
        break;
    }
}

void ScenarioLifecycleCtrlsScript::update_variable_value(const QString &varkeyword, const QString &value, bool bCreateBind)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        auto createSpaces = [&](const QString& spacename) {
            StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
            if (!pStateEvaluatorSpace)
            {
                std::string defaultval = "";
                m_pStateEvaluatorSpaceManager->createSpaces(spacename, defaultval);
            }
        };

        if (bCreateBind)
        {
            createSpaces(varkeyword);
            bind_space_to_script(varkeyword);
        }
        m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(varkeyword, value.toStdString());
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentHandle)
        {
            VariablesSpace::DATATYPE_STRING defaultval = value.toStdString();
            m_AgentHandle->m_AgentSpaceManager.createVariable(varkeyword.toStdString(), defaultval, 0);
        }
    }
    break;
    default:
        break;
    }

}

void ScenarioLifecycleCtrlsScript::appendCriterions(const QString &criterionKeyword,
                                                    const QString &criterionType,
                                                    const QStringList &criterionVariables,
                                                    const QString &criterionExpr)
{
    iagnt::Instagent* _agent = m_agent;

    if(!_agent)
    {
        return;
    }
    if(m_criterions.find(criterionKeyword) == m_criterions.end())
    {
        tagCriterions _tagCriterions;
        _tagCriterions.criterionType_ = criterionType;
        _tagCriterions.criterionExpr_ = criterionExpr;
        _tagCriterions.scriptActivated = true;
        _tagCriterions.bResult = false;

        double defaultval = 0.0;
        update_variable_value(criterionKeyword, defaultval);
        for (auto item : criterionVariables)
        {
            const QString& var_name = item;
            tagCriterions::tagCriterionsVar _tagCriterionsVar;
            _tagCriterionsVar.varType_ = iagnt::AGENT_VARDEF_NUMBER;
            auto vardef = _agent->vardefs()->vardef_or_null(var_name);
            if (vardef)
            {
                _tagCriterionsVar.varType_ = vardef->varType();
                switch (_tagCriterionsVar.varType_)
                {
                case AGENT_VARDEF_NUMBER:
                {
                    double val_d = 0.0;
                    if (_agent->varpool()->get_var_data(var_name, val_d))
                    {
                        this->update_variable_value(var_name, val_d);
                    }
                } break;
                case AGENT_VARDEF_INTEGER:
                {
                    int32_t val_i = 0;
                    if (_agent->varpool()->get_var_data(var_name, val_i))
                    {
                        this->update_variable_value(var_name, (double)val_i);
                    }
                } break;
                case AGENT_VARDEF_STRING:
                {
                    QString val_s;
                    if (_agent->varpool()->get_var_data_string(var_name, val_s))
                    {
                        this->update_variable_value(var_name, val_s);
                    }
                } break;
                case AGENT_VARDEF_BYTES:
                {
                } break;
                case AGENT_VARDEF_STRINGS:
                {
                } break;
                case AGENT_VARDEF_POSITION:
                {
                } break;
                case AGENT_VARDEF_LOCATION:
                {
                } break;
                case AGENT_VARDEF_WAYPOINTS:
                {
                } break;
                default:
                    break;
                }
            }
            else
            {
                double val_d = 0.0;
                this->update_variable_value(var_name, val_d);
            }
            _tagCriterions.criterionVariables_.insert(std::make_pair(item, std::move(_tagCriterionsVar)));
            update_variable_value(item, defaultval);
        }
        m_criterions.insert(std::make_pair(criterionKeyword,std::move(_tagCriterions)));
    }
}

void ScenarioLifecycleCtrlsScript::updateCriterions(const QString& criterionKeyword,const QString& criterionExpr, bool scriptActivated)
{
    iagnt::Instagent* _agent = m_agent;
    if (!_agent)
    {
        return;
    }
    auto itor = m_criterions.find(criterionKeyword);
    if (itor == m_criterions.end())
    {
        return;
    }
    else
    {
        {
            tagCriterions& _tagCriterions = itor->second;;
            _tagCriterions.criterionExpr_ = criterionExpr;
            _tagCriterions.scriptActivated = scriptActivated;
        }
        {
            QString validexpression;
            for (auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
            {
                tagCriterions& _tagCriterions = itor->second;
                /////////////////////////////////////////////////////////////////////////////////////
                if (_tagCriterions.scriptActivated)
                {
                    validexpression += _tagCriterions.criterionExpr_;
                    validexpression += "\n";
                    /////////////////////////////////////////////////////////////////////////////////////
                    _tagCriterions.bResult = false;
                }
            }
            if (validexpression.isEmpty())
            {
                scriptActivated = false;
            }

            VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
            m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptActived(_eScriptType, m_script_id, scriptActivated);
            m_pAgentHandleProcessor->get_pAgentScript()->updateChaiScriptExpression(_eScriptType, m_script_id, std::move(validexpression.toStdString()));
        }
    }
}

void ScenarioLifecycleCtrlsScript::getCriterions(const QString& criterionKeyword, QString& criterionExpr, bool& scriptActivated)
{
    iagnt::Instagent* _agent = m_agent;
    if (!_agent)
    {
        return;
    }
    auto itor = m_criterions.find(criterionKeyword);
    if (itor == m_criterions.end())
    {
        return;
    }
    else
    {
        {
            criterionExpr = itor->second.criterionExpr_;
            scriptActivated = itor->second.scriptActivated;
        }
        {
            VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
            auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, m_script_id);
            if (pscript.has_value() && pscript.value())
            {
                scriptActivated &= pscript.value()->script_activated();
            }
        }
    }
}

bool ScenarioLifecycleCtrlsScript::init_expression(const QString &expression)
{
    this->init(expression);
    QStringList error;
    m_exprtk_status = this->engage(m_agent, error);
    return m_exprtk_status;
}

bool ScenarioLifecycleCtrlsScript::deal_evaluate()
{
    if(m_criterions.empty() || !m_exprtk_status)
    {
        return false;
    }
    update_agent_variable_value();
    expr_evaluate();
    return true;
}

void ScenarioLifecycleCtrlsScript::registerVarScript()
{

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentScript)
        {
            VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE _eScriptType = VariablesSpace::tagChaiInstance::E_SCRIPT_TYPE_SCENARIOLIFE;
            auto pscript = m_pAgentHandleProcessor->get_pAgentScript()->getChaiScript(_eScriptType, m_script_id);
            if (pscript.has_value() && pscript.value())
            {
                if (m_AgentHandle)
                {
                    m_AgentHandle->registerVariablesToChaiScript(pscript.value());
                }
            }
        }
    }
    break;
    default:
        break;
    }
}

bool ScenarioLifecycleCtrlsScript::init_default_value()
{
    if(m_criterions.empty())
    {
        return false;
    }

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        this->script()->reset();
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        //if (m_AgentHandle)
        //{
        //    m_AgentHandle->reset();
        //}
    }
    break;
    default:
        break;
    }
    QString validexpression;
    for(auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
    {
        const QString & criterionKeyword = itor->first;
        tagCriterions &_tagCriterions = itor->second;
        /////////////////////////////////////////////////////////////////////////////////////
        validexpression += _tagCriterions.criterionExpr_;
        validexpression += "\n";
        /////////////////////////////////////////////////////////////////////////////////////
        _tagCriterions.bResult = false;
        double defaultval = 0.0;
        update_variable_value(criterionKeyword,defaultval);
        for(auto itor = _tagCriterions.criterionVariables_.begin();
             itor != _tagCriterions.criterionVariables_.end();
             itor++)
        {
            switch (itor->second.varType_)
            {
            case AGENT_VARDEF_NUMBER:
            {
                double val_d = 0.0;
                this->update_variable_value(itor->first, val_d);
            } break;
            case AGENT_VARDEF_INTEGER:
            {            
                int32_t val_i = 0;
                this->update_variable_value(itor->first,(double)val_i);
            } break;
            case AGENT_VARDEF_STRING:
            {          
                QString val_s = "";
                this->update_variable_value(itor->first, val_s);
            } break;
            case AGENT_VARDEF_BYTES:
            {
            } break;
            case AGENT_VARDEF_STRINGS:
            {
            } break;
            case AGENT_VARDEF_POSITION:
            {
            } break;
            case AGENT_VARDEF_LOCATION:
            {
            } break;
            case AGENT_VARDEF_WAYPOINTS:
            {
            } break;
            default:
                break;
            }
        }
        /////////////////////////////////////////////////////////////////////////////////////
    }
    this->init(validexpression);

    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        if (m_pExprtkScriptFunctionPool)
        {
            this->add_function_ptr(m_pExprtkScriptFunctionPool);
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
    QStringList error;
    m_exprtk_status = this->engage(m_agent, error);
    return m_exprtk_status;
}

void ScenarioLifecycleCtrlsScript::update_agent_variable_value()
{
    iagnt::Instagent* _agent = m_agent;

    if(m_exprtk_status && _agent)
    {
        for(auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
        {
            const QString & criterionKeyword = itor->first;
            tagCriterions &_tagCriterions = itor->second;
            switch (InstagentScriptBase::get_script_version())
            {
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
            {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
                double defaultval = 0.0;
                m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(criterionKeyword, defaultval);
#endif
            }
            break;
            case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
            {
                if (m_AgentHandle)
                {
                    VariablesSpace::DATATYPE_NUMERICAL defaultval = 0.0;
                    m_AgentHandle->m_AgentSpaceManager.createVariable(criterionKeyword.toStdString(), defaultval, 0);
                }
            }
            break;
            default:
                break;
            }

            /////////////////////////////////////////////////////////////////////////////////////
            if(_tagCriterions.criterionType_ == "AgentVarValue")
            {
                auto criterionVariables_itor = _tagCriterions.criterionVariables_.begin();
                while(criterionVariables_itor != _tagCriterions.criterionVariables_.end())
                {
                    const QString &var_name = criterionVariables_itor->first;
                    tagCriterions::tagCriterionsVar &_tagCriterionsVar = criterionVariables_itor->second;

                    switch (criterionVariables_itor->second.varType_)
                    {
                    case AGENT_VARDEF_NUMBER:
                    {
                        double val_d = 0.0;
                        auto vardef = _agent->vardefs()->vardef_or_null(var_name);
                        if (vardef)
                        {
                            _agent->varpool()->get_var_data(var_name, val_d);
                        }

                        //std::cout<<" var_name "<<var_name.toStdString()<<" "<<_tagCriterionsVar.val_d<<"\n";
                        this->update_variable_value(criterionVariables_itor->first, val_d, false);
                    } break;
                    case AGENT_VARDEF_INTEGER:
                    {
                        auto vardef = _agent->vardefs()->vardef_or_null(var_name);

                        int32_t val_i = 0;

                        if (vardef)
                        {
                            _agent->varpool()->get_var_data(var_name, val_i);
                        }

                        this->update_variable_value(criterionVariables_itor->first,(double)val_i, false);
                    } break;
                    case AGENT_VARDEF_STRING:
                    {
                        QString val_s;
                        auto vardef = _agent->vardefs()->vardef_or_null(var_name);
                        if (vardef)
                        {
                            _agent->varpool()->get_var_data(var_name, val_s);
                        }
                        this->update_variable_value(criterionVariables_itor->first, val_s, false);
                    } break;
                    case AGENT_VARDEF_BYTES:
                    {
                    } break;
                    case AGENT_VARDEF_STRINGS:
                    {
                    } break;
                    case AGENT_VARDEF_POSITION:
                    {
                    } break;
                    case AGENT_VARDEF_LOCATION:
                    {
                    } break;
                    case AGENT_VARDEF_WAYPOINTS:
                    {
                    } break;
                    default:
                        break;
                    }
                    criterionVariables_itor++;
                }
            }
            else if(_tagCriterions.criterionType_ == "AgentLocationStatus")
            {
                double lon = 0.0;
                double lat = 0.0;
                double hgt = 0.0;
                int ref = 0;
                _agent->position(lon,lat,hgt,ref);

                auto criterionVariables_itor = _tagCriterions.criterionVariables_.find("longitude");
                if(criterionVariables_itor != _tagCriterions.criterionVariables_.end())
                {
                    this->update_variable_value(criterionVariables_itor->first, lon,false);
                }

                criterionVariables_itor = _tagCriterions.criterionVariables_.find("latitude");
                if(criterionVariables_itor != _tagCriterions.criterionVariables_.end())
                {
                    this->update_variable_value(criterionVariables_itor->first, lat,false);
                }

                criterionVariables_itor = _tagCriterions.criterionVariables_.find("altitude");
                if(criterionVariables_itor != _tagCriterions.criterionVariables_.end())
                {
                    this->update_variable_value(criterionVariables_itor->first, hgt,false);
                }
            }
            /////////////////////////////////////////////////////////////////////////////////////
        }
    }
}


bool ScenarioLifecycleCtrlsScript::get_space_vale_to_script(const QString &spacename)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
        if (pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if (ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE == pStateEvaluatorSpace->getEvaluatorType())
                {
                    NUMERICAL_TYPE* dptr = reinterpret_cast<NUMERICAL_TYPE*>(ptr);
                    if (dptr)
                    {
                        return (fabs(*dptr - 0.0) < EPSILON_7) ? false : true;
                    }
                }
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
        if (m_AgentHandle)
        {
            auto value = m_AgentHandle->m_AgentSpaceManager.getVariable<VariablesSpace::DATATYPE_NUMERICAL>(spacename.toStdString());
            if (value.has_value())
            {
                return (fabs(value.value().get() - 0.0) < EPSILON_7) ? false : true;
            }
        }
    }
    break;
    default:
        break;
    }
    return false;
};

void ScenarioLifecycleCtrlsScript::expr_evaluate()
{
    this->reevaluate();

    for(auto itor = m_criterions.begin(); itor != m_criterions.end(); itor++)
    {
        const QString & criterionKeyword = itor->first;
        tagCriterions &_tagCriterions = itor->second;
        /////////////////////////////////////////////////////////////////////////////////////
        _tagCriterions.bResult = get_space_vale_to_script(criterionKeyword);
        /////////////////////////////////////////////////////////////////////////////////////
//        if(_tagCriterions.bResult)
//        {
//            std::string ret = _tagCriterions.bResult?"true":"false";
//            std::cout<<" criterionKeyword "<<criterionKeyword.toStdString()<<" "<<ret<<"\n";
//        }
    }
}

void ScenarioLifecycleCtrlsScript::bind_space_to_script(const QString &spacename)
{
    switch (InstagentScriptBase::get_script_version())
    {
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_EXPRTK:
    {
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
        StateEvaluatorSpace* pStateEvaluatorSpace = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
        if (pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if (ptr)
            {
                if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE == pStateEvaluatorSpace->getEvaluatorType())
                {
                    NUMERICAL_TYPE* dptr = reinterpret_cast<NUMERICAL_TYPE*>(ptr);
                    if (dptr)
                    {
                        this->insert_variable_by_default(spacename, dptr);
                    }
                }
                else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING == pStateEvaluatorSpace->getEvaluatorType())
                {
                    STRING_TYPE* dptr = reinterpret_cast<STRING_TYPE*>(ptr);
                    if (dptr)
                    {
                        this->insert_variable_by_default(spacename, dptr);
                    }
                }
            }
        }
#endif
    }
    break;
    case InstagentScriptBase::E_EVALUATE_SCRIPT_TYPE_BY_CHAISCRIPT:
    {
    }
    break;
    default:
        break;
    }
}


}
