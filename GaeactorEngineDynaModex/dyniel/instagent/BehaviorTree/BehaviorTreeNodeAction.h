#ifndef BEHAVIORTREENODEACTION_H
#define BEHAVIORTREENODEACTION_H

#include <QObject>
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentGlobals.h"
#include "BehaviorTreeNode.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT BehaviorTreeNodeAction : public BehaviorTreeNode
{
    Q_OBJECT
public:
    explicit BehaviorTreeNodeAction(BehaviorTree* bt,
                                    QObject *parent);
    virtual ~BehaviorTreeNodeAction();

    virtual void from_json(const QJsonObject& jo) override;
    virtual void to_json(QJsonObject& jo) override;

    virtual void init(const QString& expression = QString()) override;
    virtual bool engage(iagnt::Instagent* agent, QStringList & error) override;
    virtual void reevaluate() override;
    virtual BehaviorTreeNodeReturnType behave() override;

protected:
    virtual bool isScriptActivated() override;

private:

    QStringList btndAxnKeywords_;
    /**
     * @brief btndAxns_
     * 一个行为树节点可以绑定多个动作
     * axn keyword -> input axn json
     */
    QHash<QString, BehaviorTreeNodeActionInputObject> btndAxns_;


};

}



#endif // BEHAVIORTREENODEACTION_H
