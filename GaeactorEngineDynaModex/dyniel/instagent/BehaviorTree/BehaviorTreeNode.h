#ifndef BEHAVIORTREENODE_H
#define BEHAVIORTREENODE_H

#include <QObject>
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentGlobals.h"
#include "InstagentScript/InstagentScriptBase.h"
#include "instagent_export_globals.h"

namespace iagnt {

class BehaviorTree;
class StateEvaluatorSpaceManager;
class INSTAGENT_EXPORT BehaviorTreeNode : public InstagentScriptBase
{
    Q_OBJECT
public:
    explicit BehaviorTreeNode(BehaviorTree* bt, QObject *parent);
    virtual ~BehaviorTreeNode();

    virtual void from_json(const QJsonObject& jo);
    virtual void to_json(QJsonObject& jo);

    BehaviorTreeNodeIdType btndKey() const;
    void setBtndKey(const BehaviorTreeNodeIdType &newBtndKey);

    QString btndName() const;
    void setBtndName(const QString &newBtndName);

    QString btndNameI18n() const;
    void setBtndNameI18n(const QString &newBtndNameI18n);

public:

    virtual BehaviorTreeNodeReturnType behave() = 0;

    BehaviorTreeNodeType btndType() const;
    void setBtndType(BehaviorTreeNodeType newBtndType);

    static BehaviorTreeNodeType extractBtndType(const QJsonObject& jo);

    QString btndKeyword() const;
    void setBtndKeyword(const QString &newBtndKeyword);

protected:

    BehaviorTree *behaviorTree() const;
    virtual bool isScriptActivated();

private:
    BehaviorTree* bt_ = nullptr;
    BehaviorTreeNodeIdType btndKey_;
    QString btndKeyword_;
    QString btndName_;
    QString btndNameI18n_;
    BehaviorTreeNodeType btndType_;
    bool isScriptAcitvated_ = false;

protected:

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    StateEvaluatorSpaceManager * m_pStateEvaluatorSpaceManager = nullptr;
#endif
};


}



#endif // BEHAVIORTREENODE_H
