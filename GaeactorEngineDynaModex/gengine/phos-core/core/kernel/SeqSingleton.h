#ifndef SEQUENCESINGLETON_H
#define SEQUENCESINGLETON_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

/**
 * @brief The SeqSingleton class
 *
 * 物理连接的单例模式，初始化一次后全局使用
 * 1. 懒加载
 * 2. 加互斥锁且线程安全
 *
 * https://www.modernescpp.com/index.php/thread-safe-initialization-of-a-singleton
 *
 * 线程安全实现并发单例方式——Meyers Singleton,
 * 使用C++11标准中的static variable block scope实现（标准支持意味着汇编语言级别的加速）
 *
 */
class AOS_KERNEL_CORE_EXPORT SeqUint8Singleton {
public:
    static SeqUint8Singleton& getInstance();
    quint8 increment();
    void reset() {index_ = 0;}
private:
    SeqUint8Singleton()= default;
    ~SeqUint8Singleton()= default;
    SeqUint8Singleton(const SeqUint8Singleton&)= delete;
    SeqUint8Singleton& operator=(const SeqUint8Singleton&)= delete;
private:
    static quint8 index_;
};

class AOS_KERNEL_CORE_EXPORT SeqUint16Singleton {
public:
    static SeqUint16Singleton& getInstance();
    quint16 increment();
    void reset() {index_ = 0;}
private:
    SeqUint16Singleton()= default;
    ~SeqUint16Singleton()= default;
    SeqUint16Singleton(const SeqUint16Singleton&)= delete;
    SeqUint16Singleton& operator=(const SeqUint16Singleton&)= delete;
private:
    static quint16 index_;
};

class AOS_KERNEL_CORE_EXPORT SeqUint32Singleton {
public:
    static SeqUint32Singleton& getInstance();
    quint32 increment();
    void reset() {index_ = 0;}
private:
    SeqUint32Singleton()= default;
    ~SeqUint32Singleton()= default;
    SeqUint32Singleton(const SeqUint32Singleton&)= delete;
    SeqUint32Singleton& operator=(const SeqUint32Singleton&)= delete;
private:
    static quint32 index_;
};

class AOS_KERNEL_CORE_EXPORT SeqUint64Singleton {
public:
    static SeqUint64Singleton& getInstance();
    quint64 increment();
    void reset() {index_ = 0;}
private:
    SeqUint64Singleton()= default;
    ~SeqUint64Singleton()= default;
    SeqUint64Singleton(const SeqUint64Singleton&)= delete;
    SeqUint64Singleton& operator=(const SeqUint64Singleton&)= delete;
private:
    static quint64 index_;
};

class AOS_KERNEL_CORE_EXPORT InstanceSeqSingleton {
public:
    static InstanceSeqSingleton& getInstance();
    quint32 increment();
    void reset() {index_ = 0;}
private:
    InstanceSeqSingleton()= default;
    ~InstanceSeqSingleton()= default;
    InstanceSeqSingleton(const InstanceSeqSingleton&)= delete;
    InstanceSeqSingleton& operator=(const InstanceSeqSingleton&)= delete;
private:
    static quint32 index_;
};

class AOS_KERNEL_CORE_EXPORT InstanceIdSerialNumberGenerator {

public:

    static QString generate();

private:

    static QStringList idsn_consumed_;

};

}


#endif // SEQUENCESINGLETON_H
