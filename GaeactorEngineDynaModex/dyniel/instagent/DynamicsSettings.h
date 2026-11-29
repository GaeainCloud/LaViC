#ifndef DYNAMICSSETTINGS_H
#define DYNAMICSSETTINGS_H

#include <QObject>
#include <QString>
#include <QJsonObject>

namespace iagnt {

class DynamicsSettings : public QObject
{
    Q_OBJECT
public:
    explicit DynamicsSettings(QObject* parent = nullptr);

    QString dynPluginName = "";
    QString dynKeyword = "";
    bool dynAsDefault = false;
    QJsonObject dynSettings;

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);
};

}



#endif // DYNAMICSSETTINGS_H
