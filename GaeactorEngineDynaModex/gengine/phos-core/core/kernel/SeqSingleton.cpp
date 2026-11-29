#include "SeqSingleton.h"

quint8 aos::SeqUint8Singleton::index_ = 0;
quint16 aos::SeqUint16Singleton::index_ = 0;
quint32 aos::SeqUint32Singleton::index_ = 0;
quint64 aos::SeqUint64Singleton::index_ = 0;
quint32 aos::InstanceSeqSingleton::index_ = 0;
QStringList aos::InstanceIdSerialNumberGenerator::idsn_consumed_;

aos::SeqUint8Singleton& aos::SeqUint8Singleton::getInstance() {
    static SeqUint8Singleton instance;
    return instance;
}

quint8 aos::SeqUint8Singleton::increment()
{
    if (index_ <= UINT8_MAX) {
        return ++index_;
    } else {
        // only for safety, might never reach here
        index_ = 0;
        return index_;
    }
}

aos::SeqUint16Singleton &aos::SeqUint16Singleton::getInstance(){
    static SeqUint16Singleton instance;
    return instance;
}

quint16 aos::SeqUint16Singleton::increment()
{
    if (index_ <= UINT16_MAX) {
        return ++index_;
    } else {
        // only for safety, might never reach here
        index_ = 0;
        return index_;
    }
}

aos::SeqUint32Singleton &aos::SeqUint32Singleton::getInstance(){
    static SeqUint32Singleton instance;
    return instance;
}

quint32 aos::SeqUint32Singleton::increment()
{
    if (index_ <= UINT32_MAX) {
        return ++index_;
    } else {
        // only for safety, might never reach here
        index_ = 0;
        return index_;
    }
}

aos::SeqUint64Singleton &aos::SeqUint64Singleton::getInstance(){
    static SeqUint64Singleton instance;
    return instance;
}

quint64 aos::SeqUint64Singleton::increment()
{
    if (index_ <= UINT64_MAX) {
        return ++index_;
    } else {
        // only for safety, might never reach here
        index_ = 0;
        return index_;
    }
}

aos::InstanceSeqSingleton &aos::InstanceSeqSingleton::getInstance(){
    static InstanceSeqSingleton instance;
    return instance;
}

quint32 aos::InstanceSeqSingleton::increment()
{
    if (index_ <= UINT32_MAX) {
        return ++index_;
    } else {
        // only for safety, might never reach here
        index_ = 0;
        return index_;
    }
}

QString aos::InstanceIdSerialNumberGenerator::generate()
{
    QString idsn;
    while (true) {
        idsn = QString("E%1").arg(aos::AosKernelCommon::generate_random_string_core(aos::KernelInstanceSerialNumberWidth, "0123456789"));
        if (!idsn_consumed_.contains(idsn)) {
            idsn_consumed_.append(idsn);
            return idsn;
        }
    }
}
