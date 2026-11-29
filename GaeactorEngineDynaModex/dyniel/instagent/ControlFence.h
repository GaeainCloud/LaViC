#ifndef CONTROLFENCE_H
#define CONTROLFENCE_H

#include "instagent_export_globals.h"
#include <QObject>
#include <armadillo>
#include "InstagentGlobals.h"

namespace iagnt {

class Instagent;
class INSTAGENT_EXPORT ControlFence : public QObject
{
    Q_OBJECT
public:
    explicit ControlFence(Instagent* agent, QObject *parent);
    virtual ~ControlFence();
    void from_json(const QJsonObject &json);
    void to_json(QJsonObject& json) const;

    Instagent *agent() const;

    QString fenceKey() const;
    void setFenceKey(const QString &newFenceKey);

    QString fenceKeyword() const;
    void setFenceKeyword(const QString &newFenceKeyword);

    POSITION_FRAME fenceFrame() const;
    void setFenceFrame(POSITION_FRAME newFenceFrame);

    QStringList fenceLabels() const;
    void setFenceLabels(const QStringList &newFenceLabels);

    QString fenceName() const;
    void setFenceName(const QString &newFenceName);

    QString fenceNameI18n() const;
    void setFenceNameI18n(const QString &newFenceNameI18n);

    QString fenceGeojson() const;
    void setFenceGeojson(const QString &newFenceGeojson);

    QStringList fenceTalk() const;
    void setFenceTalk(const QStringList &newFenceTalk);

private:

    // agent_ is a pointer to the Instagent object that owns this fence
    Instagent* agent_;

    // the fence key, the signature
    QString fenceKey_;

    // the fence keyword
    QString fenceKeyword_;

    // the fence frame
    POSITION_FRAME fenceFrame_;

    // the fence labels
    QStringList fenceLabels_;

    // the fence name
    QString fenceName_;

    // the fence name i18n
    QString fenceNameI18n_;

    // the fence geojson
    QString fenceGeojson_;

    /**
     * @brief fenceTalk_
     * POI字段的自然语言描述
     */
    QStringList fenceTalk_;
};

}



#endif // CONTROLFENCE_H
