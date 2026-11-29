#include "BehaviorTreeNodeSelective.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif
#include "InstagentScript/InstagentScriptBase.h"
#include "BehaviorTree.h"

namespace iagnt {

BehaviorTreeNodeSelective::BehaviorTreeNodeSelective(BehaviorTree* bt,
                                                   QObject *parent)
    : BehaviorTreeNode{bt, parent}
{
}

void BehaviorTreeNodeSelective::from_json(const QJsonObject &jo) {
    BehaviorTreeNode::from_json(jo);
}

void BehaviorTreeNodeSelective::to_json(QJsonObject &jo) {
    BehaviorTreeNode::to_json(jo);
}

BehaviorTreeNodeSelective::~BehaviorTreeNodeSelective()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }
#endif
}


void BehaviorTreeNodeSelective::init(const QString &expression)
{
    // DO NOTHING
}

bool BehaviorTreeNodeSelective::engage(Instagent *agent, QStringList &error)
{
    // Action Node does not perform engage
    // return trivial engagement
    return true;
}

void BehaviorTreeNodeSelective::reevaluate()
{
    // DO NOTHING
}

BehaviorTreeNodeReturnType BehaviorTreeNodeSelective::behave()
{
    auto childKeys = behaviorTree()->getChildBtnds(this->btndKey());
    for (auto childKey : childKeys) {
        auto btnd = behaviorTree()->nodeOrNull(childKey);
        if (btnd) {
            auto rettype = btnd->behave();
            if (rettype == BTND_RETTYPE_SUCCESS) {
                return BTND_RETTYPE_SUCCESS;
            }
        }
    }
    return BTND_RETTYPE_FAILURE;
}

bool BehaviorTreeNodeSelective::isScriptActivated()
{
    return false;
}

}


