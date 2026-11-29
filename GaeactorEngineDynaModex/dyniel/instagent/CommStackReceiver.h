#ifndef COMMSTACKRECEIVER_H
#define COMMSTACKRECEIVER_H

#include <QObject>
#include "CommStackSettings.h"
#include "InstSensingMediaPhysics.h"

#include "instagent_export_globals.h"

namespace iagnt {
class Instagent;
class INSTAGENT_EXPORT CommStackReceiver : public QObject
{
    Q_OBJECT
public:
    explicit CommStackReceiver(Instagent* agent, QObject *parent);
    virtual ~CommStackReceiver();

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    // 与CommStackSettings配合使用，专用于处理运行时CommStack投递来的数据报内容并完成Agent内含数据映射的
    bool receive_commstack_frame(const QString& usage,
                                 const QString& engineKeyedName,
                                 const QString& frameHexTxt);

    QStringList commstack_usages_;

    QHash<QString, ifldmd::InstSensingMediaPhysics> physics_set_;

    QStringList getKeywords(const QString& usage,
                            const QString& engineKeyedName);

private:

    Instagent* agent_ = nullptr;

    // comm stack usage -> comm stack settings
    QHash<QString, cmmstk::CommStackSettings> settings_;

};
}


#endif // COMMSTACKRECEIVER_H
