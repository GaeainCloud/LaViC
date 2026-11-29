#include "BehaviorTreeNode.h"
#include "InstagentCommon.h"
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
#include "StateEvaluatorSpaceManager.h"
#endif

namespace iagnt {

BehaviorTreeNode::BehaviorTreeNode(BehaviorTree* bt, QObject *parent)
    : InstagentScriptBase{nullptr}
    , bt_(bt)
    , btndKey_(QString("btnd_%1").arg(iagnt::InstagentCommon::generate_random_string()))

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    , m_pStateEvaluatorSpaceManager(nullptr)
#endif
{

}

BehaviorTreeNode::~BehaviorTreeNode()
{
}

void BehaviorTreeNode::from_json(const QJsonObject &jo)
{

    /**
     *         {
     *              "btndkey" : "btnd_1234567890",
     *              "btndName" : "",
     *              "btndNameI18n" : "",
     *              "btndKeyword" : "",
     *              "btndType" : 0,
     *              "btndAxns" : [
     *                  {
     *                      "btndAxnKey" : "",
     *                      "btndAxnInputObject" : ""
     *                  }
     *              ],
     *              "btndScriptActivated" : false,
     *              "btndScript" : []
     *          }
     *
     */
    this->btndKey_ = jo["btndKey"].toString();
    this->btndKeyword_ = jo["btndKeyword"].toString();
    this->btndName_ = jo["btndName"].toString();
    this->btndNameI18n_ = jo["btndNameI18n"].toString();
    this->btndType_ = static_cast<BehaviorTreeNodeType>(jo["btndType"].toInt());
    this->isScriptAcitvated_ = this->isScriptActivated();
}

void BehaviorTreeNode::to_json(QJsonObject &jo)
{
    jo["btndKey"] = this->btndKey_;
    jo["btndKeyword"] = this->btndKeyword_;
    jo["btndName"] = this->btndName_;
    jo["btndNameI18n"] = this->btndNameI18n_;
    jo["btndType"] = static_cast<int>(this->btndType_);
    jo["btndScriptActivated"] = this->isScriptAcitvated_;
}

BehaviorTreeNodeType BehaviorTreeNode::extractBtndType(const QJsonObject &jo)
{
    return static_cast<BehaviorTreeNodeType>(jo["btndType"].toInt());
}

BehaviorTreeNodeIdType BehaviorTreeNode::btndKey() const
{
    return btndKey_;
}

void BehaviorTreeNode::setBtndKey(const BehaviorTreeNodeIdType &newBtndKey)
{
    btndKey_ = newBtndKey;
}

QString BehaviorTreeNode::btndName() const
{
    return btndName_;
}

void BehaviorTreeNode::setBtndName(const QString &newBtndName)
{
    btndName_ = newBtndName;
}

QString BehaviorTreeNode::btndNameI18n() const
{
    return btndNameI18n_;
}

void BehaviorTreeNode::setBtndNameI18n(const QString &newBtndNameI18n)
{
    btndNameI18n_ = newBtndNameI18n;
}

bool BehaviorTreeNode::isScriptActivated()
{
    return false;
}

BehaviorTree *BehaviorTreeNode::behaviorTree() const
{
    return bt_;
}

QString BehaviorTreeNode::btndKeyword() const
{
    return btndKeyword_;
}

void BehaviorTreeNode::setBtndKeyword(const QString &newBtndKeyword)
{
    btndKeyword_ = newBtndKeyword;
}

BehaviorTreeNodeType BehaviorTreeNode::btndType() const
{
    return btndType_;
}

void BehaviorTreeNode::setBtndType(BehaviorTreeNodeType newBtndType)
{
    btndType_ = newBtndType;
}




}


