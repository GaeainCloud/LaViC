#ifndef PARAMETERPARCEL_H
#define PARAMETERPARCEL_H

#include <QObject>
#include <QCborArray>
#include <QCborMap>
#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

/**
 * @brief The ParameterParcel class
 * 参数数据包，包含有上队列和下队列时的基本数据，数据以frama报文中唯一名称标定，与前端共享
 *
 */
namespace aos {

class FrameEngineCore;
//class FrameDef;
class AOS_KERNEL_CORE_EXPORT ParameterParcel : public QObject
{
    Q_OBJECT
public:

    explicit ParameterParcel(QByteArray msg_key, QObject *parent = nullptr);
    virtual ~ParameterParcel();

//    void init_caches(aos::FrameDef* fdef, aos::FrameEngineCore* engine);
    void init_caches(aos::FrameEngineCore* engine);

    void from_cbor(const QCborMap cbor);
    void to_cbor(QCborMap& cbor);

    QByteArray msgkey() const;
    QByteArray orig() const;

//    QVector<aos::ParcelSegment>& cache();
    QVector<QByteArray>& cache();


private:

    QByteArray msgkey_;
    QByteArray orig_; // 原始二进制报文
    long epoch_;
    QCborArray params_;  // 参数列表，一列整数或二进制数据的序列
//    QVector<aos::ParcelSegment> cache_;
    QVector<QByteArray> cache_;
//    std::vector<uint8_t&> cache_;

};

}


#endif // PARAMETERPARCEL_H
