#include "BehaviorTreeNodeSequential.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif
#include "InstagentScript/InstagentScriptBase.h"
#include "BehaviorTree.h"

namespace iagnt {

BehaviorTreeNodeSequential::BehaviorTreeNodeSequential(BehaviorTree* bt,
                                                       QObject *parent)
    : BehaviorTreeNode{bt, parent}
{
}

void BehaviorTreeNodeSequential::from_json(const QJsonObject &jo) {
    BehaviorTreeNode::from_json(jo);
}

void BehaviorTreeNodeSequential::to_json(QJsonObject &jo) {
    BehaviorTreeNode::to_json(jo);
}

BehaviorTreeNodeSequential::~BehaviorTreeNodeSequential()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }
#endif
}


void BehaviorTreeNodeSequential::init(const QString &expression)
{
    // DO NOTHING
}

bool BehaviorTreeNodeSequential::engage(Instagent *agent, QStringList &error)
{
    // Action Node does not perform engage
    // return trivial engagement
    return true;
}

void BehaviorTreeNodeSequential::reevaluate()
{
    // DO NOTHING
}

BehaviorTreeNodeReturnType BehaviorTreeNodeSequential::behave()
{
    auto childKeys = behaviorTree()->getChildBtnds(this->btndKey());
    for (auto childKey : childKeys) {
        auto btnd = behaviorTree()->nodeOrNull(childKey);
        if (btnd) {
            auto rettype = btnd->behave();
            if (rettype == BTND_RETTYPE_FAILURE) {
                return BTND_RETTYPE_FAILURE;
            }
        }
    }
    return BTND_RETTYPE_SUCCESS;
}

bool BehaviorTreeNodeSequential::isScriptActivated()
{
    return false;
}

}


