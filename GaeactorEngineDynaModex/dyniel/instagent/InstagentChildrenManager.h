#ifndef INSTAGENTCHILDRENMANAGER_H
#define INSTAGENTCHILDRENMANAGER_H

#include <QObject>
#include <QString>
#include <QHash>
#include <QByteArray>

namespace iagnt {

class Instagnt;
class InstagentsRelationOffset;
class InstagentChildrenManager : public QObject
{
    Q_OBJECT
public:
    explicit InstagentChildrenManager(Instagnt* parent_instagent,  QObject *parent = nullptr);

private:

    Instagnt* parent_instagent_;

    /**
     * @brief children_
     * child instagent id -> relation
     */
    QHash<QByteArray, InstagentsRelationOffset*> children_;



};


}



#endif // INSTAGENTCHILDRENMANAGER_H
