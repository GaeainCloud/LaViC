#include "BehaviorTreeNodeConditional.h"
#include "InstagentCommon.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif

namespace iagnt {


BehaviorTreeNodeConditional::BehaviorTreeNodeConditional(BehaviorTree *bt,
                                                         QObject *parent)
    : BehaviorTreeNode(bt, parent)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    this->m_pStateEvaluatorSpaceManager = new StateEvaluatorSpaceManager(nullptr);
#endif
}

BehaviorTreeNodeConditional::~BehaviorTreeNodeConditional()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }
#endif
}

void BehaviorTreeNodeConditional::from_json(const QJsonObject &jo) {

    BehaviorTreeNode::from_json(jo);

    auto scrptja = jo["btndScript"].toArray();
    this->btndScript_ = iagnt::InstagentCommon::json_array_to_stringlist(scrptja);
    this->tmpScript_ = this->btndScript_.join("\n");
    auto talkja = jo["btndTalk"].toArray();
    this->btndTalk_ = iagnt::InstagentCommon::json_array_to_stringlist(talkja);


}

void BehaviorTreeNodeConditional::to_json(QJsonObject &jo) {
    BehaviorTreeNode::to_json(jo);

    jo["btndScript"] = iagnt::InstagentCommon::stringlist_to_json_array(this->btndScript_);
    jo["btndTalk"] = iagnt::InstagentCommon::stringlist_to_json_array(this->btndTalk_);

}


void BehaviorTreeNodeConditional::init(const QString &expression)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK

    this->script()->reset();
    if(expression.trimmed().isEmpty()) {
        this->script()->set_expression(tmpScript_);
    } else {
        this->script()->set_expression(expression);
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
    bind_space_to_script(BehavorTreeConditionalNodeResult);
#endif
}

bool BehaviorTreeNodeConditional::engage(Instagent *agent, QStringList &error)
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    const auto good = this->script()->engage(error);
    set_well_engaged(good);
    return good;
#endif
    return false;
}

void BehaviorTreeNodeConditional::reevaluate()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if (well_engaged()) {
        this->script()->evaluate();
    } else {
        std::cout<<"engaged have some error"<<std::endl;
    }
#endif
}



BehaviorTreeNodeReturnType BehaviorTreeNodeConditional::behave()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    auto r = this->script()->get_variable_qstring(BehavorTreeConditionalNodeResult) != 0.0;
    if (r) {
        return BTND_RETTYPE_SUCCESS;
    }
#endif
    return BTND_RETTYPE_FAILURE;
}

bool BehaviorTreeNodeConditional::isScriptActivated()
{
    return true;
}


}


