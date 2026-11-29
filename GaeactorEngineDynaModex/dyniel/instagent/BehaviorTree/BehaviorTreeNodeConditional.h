#ifndef BEHAVIORTREENODECONDITIONAL_H
#define BEHAVIORTREENODECONDITIONAL_H

#include <QObject>
#include <QHash>
#include <QJsonObject>
#include <QJsonArray>
#include "InstagentGlobals.h"
#include "BehaviorTreeNode.h"
#include "instagent_export_globals.h"

namespace iagnt {

class INSTAGENT_EXPORT BehaviorTreeNodeConditional : public BehaviorTreeNode
{
    Q_OBJECT
public:
    explicit BehaviorTreeNodeConditional(BehaviorTree* bt,
                                         QObject *parent);
    virtual ~BehaviorTreeNodeConditional();

    virtual void from_json(const QJsonObject& jo) override;
    virtual void to_json(QJsonObject& jo) override;

    virtual void init(const QString& expression = QString()) override;
    virtual bool engage(iagnt::Instagent* agent, QStringList &error) override;
    virtual void reevaluate() override;

    virtual BehaviorTreeNodeReturnType behave() override;

protected:

    virtual bool isScriptActivated() override;

private:

    QStringList btndScript_ = QStringList();
    QStringList btndTalk_ = QStringList();
    QString tmpScript_;
};

}


#endif // BEHAVIORTREENODECONDITIONAL_H
