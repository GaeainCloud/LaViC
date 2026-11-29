#ifndef VARIABLEDECORATORBASE_H
#define VARIABLEDECORATORBASE_H

#include <QObject>
#include <QJsonObject>
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;
class INSTAGENT_EXPORT VariableDecoratorBase : public QObject
{
    Q_OBJECT
public:
    explicit VariableDecoratorBase(QObject *parent);

    void from_json(const QJsonObject& json);

    QString plugin_name() const;

    /**
     * @brief bind_agent
     * 这个函数定位接口函数，用于装饰器插件可以拿到agent实例去获取全局资源用于做参数装饰
     * @param agent
     * @param bind_key
     */
    void bind_agent(Instagent *agent, QString& bind_key);
    Instagent *agent() const;

    QString bind_key() const;
    void set_bind_key(const QString &newBind_key);

    /**
     * @brief decorate
     *
     * @param original
     * @return
     */
    virtual QJsonArray decorate(const QJsonArray& original, const QJsonArray& extras) = 0;

public:

    QString vardecorator_key() const;

    QString vardecorator_keyword() const;

    QString vardecorator_name() const;

    QString vardecorator_name_i18n() const;

    QJsonObject vardecorator_settings() const;


protected:

    void loadConfigFromJson(const QString& full_plugin_name);

private:

    Instagent *agent_ = nullptr;
    /**
     * @brief bind_key_
     * 可以通过绑定的key，获得当前的资源类型，例如poi_123456789，可以看到资源类型是poi
     */
    QString bind_key_;

private:

    QString plugin_name_;
    QString vardecorator_key_;
    QString vardecorator_keyword_;
    QString vardecorator_name_;
    QString vardecorator_name_i18n_;
    QJsonObject vardecorator_settings_;

};

}

#endif // VARIABLEDECORATORBASE_H
