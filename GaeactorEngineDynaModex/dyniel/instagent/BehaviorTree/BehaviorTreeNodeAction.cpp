#include "BehaviorTreeNodeAction.h"
#include "InstagentCommon.h"
#include "BehaviorTree.h"
#include "Instagent.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif

namespace iagnt {

BehaviorTreeNodeAction::BehaviorTreeNodeAction(BehaviorTree* bt, QObject *parent)
    : BehaviorTreeNode{bt, parent}
{
}

BehaviorTreeNodeAction::~BehaviorTreeNodeAction()
{
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    // actually in BehaviorTreeNodeAction, m_pStateEvaluatorSpaceManager will be always null
    if(m_pStateEvaluatorSpaceManager)
    {
        m_pStateEvaluatorSpaceManager->deleteLater();
    }
#endif
}

void BehaviorTreeNodeAction::from_json(const QJsonObject &jo) {
    BehaviorTreeNode::from_json(jo);
    this->btndAxnKeywords_.clear();
    this->btndAxns_.clear();
    auto btndAxnsja = jo["btndAxns"].toArray();
    for (auto ib = 0, nb = btndAxnsja.size(); ib < nb; ++ib)
    {
        auto btndAxnjo = btndAxnsja[ib].toObject();
        auto btndAxnKeyword = btndAxnjo["btndAxnKeyword"].toString();
        auto btndAxnInputObject = btndAxnjo["btndAxnInputObject"].toString();
        if (btndAxnInputObject.trimmed().isEmpty()) {
            btndAxnInputObject = "{}";
        }
        this->btndAxnKeywords_.push_back(btndAxnKeyword);
        this->btndAxns_.insert(btndAxnKeyword, iagnt::InstagentCommon::string_to_json_object(btndAxnInputObject));
    }
}

void BehaviorTreeNodeAction::to_json(QJsonObject &jo) {
    BehaviorTreeNode::to_json(jo);
    QJsonArray btndAxnsja;
    for (auto ib = 0, nb = this->btndAxnKeywords_.size(); ib < nb; ++ib)
    {
        QJsonObject btndAxnjo;
        btndAxnjo["btndAxnKeyword"] = this->btndAxnKeywords_[ib];
        auto btndAxnInputObject = this->btndAxns_[this->btndAxnKeywords_[ib]];
        btndAxnjo["btndAxnInputObject"] = iagnt::InstagentCommon::json_object_to_string(btndAxnInputObject);
        btndAxnsja.push_back(btndAxnjo);
    }
    jo["btndAxns"] = btndAxnsja;
}

void BehaviorTreeNodeAction::init(const QString &expression)
{
    // DO NOTHING
}

bool BehaviorTreeNodeAction::engage(Instagent *agent, QStringList &error)
{
    // Action Node does not perform engage
    // return trivial engagement
    return true;
}

void BehaviorTreeNodeAction::reevaluate()
{
    // DO NOTHING
}

BehaviorTreeNodeReturnType BehaviorTreeNodeAction::behave()
{
    for (auto axnKeyword : this->btndAxnKeywords_) {
        this->behaviorTree()->agent()->do_action(axnKeyword);
    }
    return BTND_RETTYPE_SUCCESS;
}

bool BehaviorTreeNodeAction::isScriptActivated()
{
    return false;
}

}


