#include "GaeaCommAdapter.h"
#include <QDebug>

// 注意：为避免额外依赖，本适配器默认不启用总线发布
// 若需要启用，请在 .pro 中将 HAS_GAEACOMM 置为 1，并正确包含/链接 GaeaComm

GaeaCommAdapter::GaeaCommAdapter(QObject* parent)
    : QObject(parent)
{
}

GaeaCommAdapter::~GaeaCommAdapter() = default;

void GaeaCommAdapter::publishWeather(const QString& areaId, const QJsonObject& model)
{
#if HAS_GAEACOMM
    // TODO: 使用 GaeaComm 发布到 ENV.WEATHER.{areaId}
#else
    Q_UNUSED(areaId)
    Q_UNUSED(model)
    qDebug() << "[GaeaCommAdapter] publishWeather skipped (HAS_GAEACOMM=0)";
#endif
}

