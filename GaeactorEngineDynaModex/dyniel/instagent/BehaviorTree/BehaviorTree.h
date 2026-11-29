#ifndef BEHAVIORTREE_H
#define BEHAVIORTREE_H

#include <QObject>
#include <QJsonObject>
#include "InstagentGlobals.h"
#include "tree.h"
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class BehaviorTreeNode;
class INSTAGENT_EXPORT BehaviorTree : public QObject
{
    Q_OBJECT
public:
    explicit BehaviorTree(Instagent* agent, QObject *parent);
    virtual ~BehaviorTree();

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    /**
     * @brief initialize
     * BT has at least one BT Node
     */
    void initialize();

    void behave();

public:

    QString btName() const;
    void setBtName(const QString &newBtName);

    QString btNameI18n() const;
    void setBtNameI18n(const QString &newBtNameI18n);

    QString btKey() const;
    Instagent *agent() const;

    BehaviorTreeNode* nodeOrNull(const QString& btndKey) const;

    QStringList getChildBtnds(const QString& btndKey);

    bool btActivated() const;
    void setBtActivated(bool newBtActivated);

private:

    Instagent* agent_ = nullptr;

    bool    btActivated_ = false;
    QString btKey_;
    QString btName_;
    QString btNameI18n_;

    tree<QString> t;

    /**
     * @brief btnds_
     * btnd key -> btnd
     */
    QHash<QString, BehaviorTreeNode*> btnds_;

    /**
     * @brief root_btndkeys_
     * 根节点keys的列表
     */
    QStringList tmp_root_btndkeys_;

    

};

}



#endif // BEHAVIORTREE_H
