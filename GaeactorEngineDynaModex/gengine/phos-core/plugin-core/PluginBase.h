
#ifndef PLUGINBASE_H
#define PLUGINBASE_H

#include <QObject>
#include "aos_kernel_core_global.h"
#include "PluginConfig.h"
#include "aosk_core_export_global.h"

namespace aos {

class AOS_KERNEL_CORE_EXPORT PluginBase : public QObject
{
    Q_OBJECT
public:

    explicit PluginBase(const QString& name, QObject *parent = nullptr);
    virtual ~PluginBase();

    QString plugin_name() const;

    aos::PluginType plugin_type() const;

    QJsonObject settings() const;
    void set_settings(QJsonObject settings);

    QJsonObject settings_for_display();

    /**
     * @brief settingskey
     * build settings_for_display() result as string key
     * @return
     */
    QString settingskey();

    QJsonArray notes() const;

protected:

protected:

private:

    aos::PluginType plugin_type_;
    QString plugin_name_;
    QJsonObject settings_;
    QJsonArray notes_;

    // 配置数据，只有通过vtag选出的配置数据是可以生效的
    aos::PluginConfig* config_;

};

}

#endif // PLUGINBASE_H
