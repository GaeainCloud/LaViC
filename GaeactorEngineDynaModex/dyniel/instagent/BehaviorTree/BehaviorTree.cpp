#include "BehaviorTree.h"
#include <QJsonArray>
#include "BehaviorTreeNode.h"
#include "InstagentCommon.h"
#include "BehaviorTreeNodeAction.h"
#include "BehaviorTreeNodeCombined.h"
#include "BehaviorTreeNodeConditional.h"
#include "BehaviorTreeNodeSelective.h"
#include "BehaviorTreeNodeSequential.h"

namespace iagnt {

BehaviorTree::BehaviorTree(Instagent* agent, QObject *parent)
    : QObject{nullptr}
    , agent_(agent)
    , btKey_(QString("bt_%1").arg(iagnt::InstagentCommon::generate_random_string()))
{

}

BehaviorTree::~BehaviorTree()
{
    DELETELATER_CONTAINER_MAP(this->btnds_)
}

void BehaviorTree::from_json(const QJsonObject &jo)
{
    this->btActivated_ = jo["btActivated"].toBool(false);
    this->btKey_ = jo["btKey"].toString();
    this->btName_ = jo["btName"].toString();
    this->btNameI18n_ = jo["btNameI18n"].toString();

    DELETELATER_CONTAINER_MAP(this->btnds_)
    this->btnds_.clear();
    this->tmp_root_btndkeys_.clear();

    QJsonArray nodes = jo["btnds"].toArray();
    std::vector<tree<QString>::iterator> iters;

    for (const QJsonValue& value : nodes) {
        QJsonObject node = value.toObject();
        int depth = node["depth"].toInt();
        auto nodejson = node["btnd"].toObject();
        auto type = BehaviorTreeNode::extractBtndType(nodejson);
        BehaviorTreeNode* btnd = nullptr;
        switch(type) {
        case BTND_TYPE_ACTION: {
            btnd = new BehaviorTreeNodeAction(this, nullptr);
            btnd->from_json(nodejson);
            break;
        }
        case BTND_TYPE_CONDTN: {
            btnd = new BehaviorTreeNodeConditional(this, nullptr);
            btnd->from_json(nodejson);
            break;
        }
        case BTND_TYPE_CMBINE: {
            btnd = new BehaviorTreeNodeCombined(this, nullptr);
            btnd->from_json(nodejson);
            break;
        }
        case BTND_TYPE_SEQNCE: {
            btnd = new BehaviorTreeNodeSequential(this, nullptr);
            btnd->from_json(nodejson);
            break;
        }
        case BTND_TYPE_SELECT: {
            btnd = new BehaviorTreeNodeSelective(this, nullptr);
            btnd->from_json(nodejson);
            break;
        }
        }

        auto str = btnd->btndKey();
        this->btnds_.insert(btnd->btndKey(), btnd);
        if (depth == 0) {
            iters.push_back(t.insert(t.begin(), str));
            tmp_root_btndkeys_.append(btnd->btndKey());
        } else {
            iters.push_back(t.append_child(iters[depth - 1], str));
        }
    }
}

void BehaviorTree::to_json(QJsonObject &jo)
{
    jo["btActivated"] = this->btActivated_;
    jo["btKey"] = this->btKey_;
    jo["btName"] = this->btName_;
    jo["btNameI18n"] = this->btNameI18n_;

    QJsonArray nodes;
    for (tree<QString>::iterator it = t.begin(); it != t.end(); ++it) {
        QJsonObject node;
        auto btndKey = *it;
        node["depth"] = t.depth(it);
        auto btnd = this->btnds_[btndKey];
        QJsonObject btndjo;
        btnd->to_json(btndjo);
        node["btnd"] = btndjo;
        nodes.append(node);
    }
    jo["btnds"] = nodes;
}

void BehaviorTree::initialize()
{

}

void BehaviorTree::behave()
{
    if (!this->btActivated()) {
        return;
    }
    for (auto btnkey : this->tmp_root_btndkeys_) {
        auto btn = this->nodeOrNull(btnkey);
        if (btn) {
            btn->behave();
        }
    }
}


QString BehaviorTree::btName() const
{
    return btName_;
}
void BehaviorTree::setBtName(const QString &newBtName)
{
    btName_ = newBtName;
}
QString BehaviorTree::btNameI18n() const
{
    return btNameI18n_;
}
void BehaviorTree::setBtNameI18n(const QString &newBtNameI18n)
{
    btNameI18n_ = newBtNameI18n;
}
QString BehaviorTree::btKey() const
{
    return btKey_;
}

Instagent *BehaviorTree::agent() const
{
    return agent_;
}

BehaviorTreeNode *BehaviorTree::nodeOrNull(const QString &btndKey) const
{
    if (this->btnds_.contains(btndKey)) {
        return this->btnds_[btndKey];
    }
    return nullptr;
}

QStringList BehaviorTree::getChildBtnds(const QString &btndKey)
{
    QStringList result;
    tree<QString>::iterator loc = std::find(t.begin(),
                                            t.end(),
                                            btndKey);
    if (loc != t.end()) {
        tree<QString>::sibling_iterator sib = t.begin(loc);
        while(sib != t.end(loc)) {
            result.append(*sib);
            ++sib;
        }
    }
    return result;
}

bool BehaviorTree::btActivated() const
{
    return btActivated_;
}

void BehaviorTree::setBtActivated(bool newBtActivated)
{
    btActivated_ = newBtActivated;
}
}
