#ifndef PLUGINCONFIG_H
#define PLUGINCONFIG_H

#include <QObject>
//#include "AosKernelCommon.h"
#include "PluginConfigCore.h"
#include "aosk_core_export_global.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT PluginConfig : public QObject
{
    Q_OBJECT
public:

    explicit PluginConfig(QJsonObject json, QObject *parent = nullptr);

    int index() const;

    int parent() const;

    PluginConfigCore *core() const;

signals:

public slots:

private:

    int index_;
    int parent_;
    PluginConfigCore* core_;

};


}


#endif // PLUGINCONFIG_H
