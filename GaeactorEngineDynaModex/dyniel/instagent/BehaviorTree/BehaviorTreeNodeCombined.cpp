#include "BehaviorTreeNodeCombined.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif
#include "InstagentScript/InstagentScriptBase.h"
#include "BehaviorTree.h"

namespace iagnt {

BehaviorTreeNodeCombined::BehaviorTreeNodeCombined(BehaviorTree* bt,
                                                   QObject *parent)
    : BehaviorTreeNode{bt, parent}
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    this->m_pStateEvaluatorSpaceManager = new StateEvaluatorSpaceManager(nullptr);
#endif
}

void BehaviorTreeNodeCombined::from_json(const QJsonObject &jo) {
    BehaviorTreeNode::from_json(jo);
}

void BehaviorTreeNodeCombined::to_json(QJsonObject &jo) {
    BehaviorTreeNode::to_json(jo);
}

BehaviorTreeNodeCombined::~BehaviorTreeNodeCombined()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }
#endif
}


void BehaviorTreeNodeCombined::init(const QString &expression)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    this->script()->reset();
    if(expression.trimmed().isEmpty()) {
        this->script()->set_expression(tmpScript_);
    } else {
        this->script()->set_expression(expression);
    }

    auto childKeys = behaviorTree()->getChildBtnds(this->btndKey());
    for (auto childKey : childKeys) {
        m_pStateEvaluatorSpaceManager->createSpaces(childKey, 0);
    }
    m_pStateEvaluatorSpaceManager->createSpaces(BehavorTreeConditionalNodeResult, 0);

    auto bind_space_to_script = [&](const QString& spacename)
    {
        StateEvaluatorSpace *pStateEvaluatorSpace  = m_pStateEvaluatorSpaceManager->getEvaluatorSpaceRefPtr_or_null(spacename);
        if(pStateEvaluatorSpace)
        {
            EVALUATOR_SPACE_PTR ptr = pStateEvaluatorSpace->getSpacePtr();
            if(ptr)
            {
                if(StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_DOUBLE ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    NUMERICAL_TYPE * dptr = reinterpret_cast<NUMERICAL_TYPE *>(ptr);
                    if(dptr)
                    {
                        this->script()->add_variable_qstring(spacename, dptr);
                    }
                }
                else if (StateEvaluatorSpace::E_KERNEL_STATE_EVALUATOR_SPACE_TYPE_STRING ==  pStateEvaluatorSpace->getEvaluatorType())
                {
                    STRING_TYPE * dptr = reinterpret_cast<STRING_TYPE *>(ptr);
                    if(dptr)
                    {
                        this->script()->add_variable_qstring(spacename, dptr);
                    }
                }
            }
        }
    };

    // use childNodeKey as condition check signature
    for (auto childKey : childKeys) {
        bind_space_to_script(childKey);
    }
    bind_space_to_script(BehavorTreeConditionalNodeResult);
#endif
}

bool BehaviorTreeNodeCombined::engage(Instagent *agent, QStringList &error)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    const auto good = this->script()->engage(error);
    set_well_engaged(good);
    return good;
#endif
    return false;
}

void BehaviorTreeNodeCombined::reevaluate()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if (well_engaged()) {
        this->script()->evaluate();
    } else {
        std::cout<<"engaged have some error"<<std::endl;
    }
#endif
}

BehaviorTreeNodeReturnType BehaviorTreeNodeCombined::behave()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    /**
     *
     * 样例脚本代码：
     *
     * var branch1 : = btnd_123456;
     * var branch2 : = btnd_234567;
     * var branch3 : = btnd_345678;
     *
     *
     *
     * btResult := branch1 == 0 and branch2 == 1 and branch3 == 2;
     *
     *
     *
     */
    auto childKeys = behaviorTree()->getChildBtnds(this->btndKey());
    for (auto childKey : childKeys) {
        auto btnd = behaviorTree()->nodeOrNull(childKey);
        if (btnd) {
            auto rettype = btnd->behave();
            this->m_pStateEvaluatorSpaceManager->updateEvaluatorSpace(btnd->btndKeyword(), static_cast<double>(rettype));
        }
    }
    if (well_engaged()) {
        this->script()->evaluate();
    }
    auto r = this->script()->get_variable_qstring(BehavorTreeConditionalNodeResult) != 0.0;
    if (r) {
        return BTND_RETTYPE_SUCCESS;
    }
#endif
    return BTND_RETTYPE_FAILURE;
}

bool BehaviorTreeNodeCombined::isScriptActivated()
{
    return true;
}

}


