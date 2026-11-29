#pragma once
#include <QObject>
#include <QJsonObject>
#include <QString>

// GaeaComm 适配器（可选）：向通信总线发布环境事件/快照
class GaeaCommAdapter : public QObject {
    Q_OBJECT
public:
    explicit GaeaCommAdapter(QObject* parent = nullptr);
    ~GaeaCommAdapter();

    // 发布天气快照
    void publishWeather(const QString& areaId, const QJsonObject& model);
};

