#include "LocalSeq.h"
#include "AosKernelCommon.h"

aos::LocalSeq::LocalSeq(QObject *parent)
    : QObject(parent)
    , index8_(0)
    , index16_(0)
    , index32_(0)
    , index64_(0)
{

}

QByteArray aos::LocalSeq::increment(int width)
{
    switch (width) {
    case 1: {
        return aos::AosKernelCommon::to_bytearray(++index8_);
    }
    case 2: {
        return aos::AosKernelCommon::to_bytearray(++index16_);
    }
    case 3: {
        auto seq = ++index16_;
        QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
        ret = ret.rightJustified(width, 0);
        return ret;
    }
    case 4: {
        return aos::AosKernelCommon::to_bytearray(++index32_);
    }
    case 5:
    case 6:
    case 7: {
        auto seq = ++index32_;
        QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
        ret = ret.rightJustified(width, 0);
        return ret;
    }
    case 8: {
        return aos::AosKernelCommon::to_bytearray(++index64_);
    }
    default: {
        auto seq = ++index64_;
        QByteArray ret = aos::AosKernelCommon::to_bytearray(seq);
        ret = ret.rightJustified(width, 0);
        return ret;
    }
    }
}

void aos::LocalSeq::reset()
{
    index8_ = 0;
    index16_ = 0;
    index32_ = 0;
    index64_ = 0;
}
