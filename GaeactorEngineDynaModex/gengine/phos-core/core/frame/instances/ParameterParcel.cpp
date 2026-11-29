#include "ParameterParcel.h"
#include <vector>
#include "core/frame/definitions/ParameterDef.h"
#include "core/frame/definitions/FrameEngineCore.h"

aos::ParameterParcel::ParameterParcel(QByteArray msgkey, QObject *parent)
    : QObject(parent)
    , msgkey_(msgkey)
{
    this->cache_.clear();
}

aos::ParameterParcel::~ParameterParcel()
{
//    for (aos::ParcelSegment seg : this->cache_) {
//        if (&(seg.byte[0]) != nullptr) {
//            free(seg.byte);
//        }
//    }
}

void aos::ParameterParcel::init_caches(aos::FrameEngineCore* engine_base)
{
    // 1. 按照长度初始化caches
//    auto create_parcel_segment = [](const char* ctmp){
//        size_t size = sizeof(aos::ParcelSegment) + sizeof(char) * (strlen(ctmp) - 1); ;
//        return static_cast<aos::ParcelSegment*>(malloc(size));
//    };
    auto create_parcel_segment = [&engine_base](aos::ParameterDefEx* pdefx){
        aos::ParameterDef* pdef = pdefx->pdef();
        return QByteArray(pdef->width(nullptr, engine_base), '#');
    };

    if (engine_base->has_frame_template(msgkey())) {
        QVector<aos::ParameterDefEx*> param_defs = engine_base->frame_template(msgkey());
        for (aos::ParameterDefEx* pdefx : param_defs) {
            QByteArray pseg = create_parcel_segment(pdefx);
            this->cache_.append(pseg);
        }
    } else {
        THROW_EXCEPTION_INFO(tr("Frame template by msgkey not found. ") + QString(msgkey().toHex(aos::HEX_SEPARATOR)));
    }
}

void aos::ParameterParcel::from_cbor(const QCborMap cbor)
{
    Q_UNUSED(cbor)
}

void aos::ParameterParcel::to_cbor(QCborMap &cbor)
{
    Q_UNUSED(cbor)
}

QVector<QByteArray>& aos::ParameterParcel::cache()
{
    return cache_;
}

QByteArray aos::ParameterParcel::orig() const
{
    return orig_;
}

QByteArray aos::ParameterParcel::msgkey() const
{
    return msgkey_;
}
