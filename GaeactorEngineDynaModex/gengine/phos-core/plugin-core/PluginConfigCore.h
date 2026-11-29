#ifndef PLUGINCONFIGCORE_H
#define PLUGINCONFIGCORE_H

#include <QObject>
#include "aos_kernel_global.h"
#include "aosk_core_export_global.h"

namespace aos {

class Selector;
class FrameDef;
class AOS_KERNEL_CORE_EXPORT PluginConfigCore : public QObject
{
    Q_OBJECT
public:
    explicit PluginConfigCore(QJsonObject json, QObject *parent = nullptr);

//    QList<aos::Selector *> based_ons() const;

//    QList<aos::Selector *> observed_bys() const;

    QList<QJsonObject> parameters() const;

    QJsonObject settings() const;

    FrameDef *frame2c() const;

    FrameDef *frame2d() const;

signals:

public slots:

private:

//    QList<aos::Selector*> based_ons_;
//    QList<aos::Selector*> observed_bys_;
    QList<QJsonObject> parameters_;
    QJsonObject settings_;
    FrameDef* frame2c_;
    FrameDef* frame2d_;
};
}


#endif // PLUGINCONFIGCORE_H
