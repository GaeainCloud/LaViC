#ifndef COMMSTACKSETTINGS_H
#define COMMSTACKSETTINGS_H

#include <QObject>
#include <QString>
#include <QHash>
#include "kernel/KernelEnginePool.h"

#include "commcluster_export_globals.h"

namespace aos {
class FrameEngineCore;
}

namespace cmmstk {

class COMMCLUSTER_EXPORT CommStackSettings : public QObject
{
    Q_OBJECT
public:
    explicit CommStackSettings(QObject *parent = nullptr);
    virtual ~CommStackSettings();

    CommStackSettings(const CommStackSettings& other);
    CommStackSettings& operator =(const CommStackSettings& other);
    bool operator ==(const CommStackSettings & other);
    bool operator !=(const CommStackSettings & other);

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);


    QString commstack_key_;

    QString usage;

    /**
     * @brief bindActions
     * 当CommClusterService回馈了报文信息回来后给到Instagent后，相当于触发了事件
     * 此时可以调用一个action实现一个动作的触发
     */
    QStringList bindActions;
    QHash<QString, QPair<QString, QString>> bindActionData_;

    // engine name/msgkey -> trigger_condition, action keyword
    QHash<QString, QPair<QString, QString>> bindActionEngineMsgkeys_;

    // engine name ordered
    QStringList refFrameMappingEngines;

    // engine name/msgkey -> var keyword ->var array index-> frame param name
    QHash<QString, QHash<QString, QHash<qint32, QString>>> refFrameMappings;

    // layer signature ordered
    QStringList comStackLayerSignatures;

    // layer signature -> plugin name -> plugin settings
    QHash<QString, QPair<QString, QJsonObject>> comStackLayers;

};

}



#endif // COMMSTACKSETTINGS_H
