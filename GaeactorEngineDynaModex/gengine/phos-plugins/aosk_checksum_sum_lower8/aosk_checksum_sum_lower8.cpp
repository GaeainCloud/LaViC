#include "aosk_checksum_sum_lower8.h"

#if QT_VERSION < 0x050000
Q_EXPORT_PLUGIN2(aosk_checksum_and_lower8, aosk_checksum_and_lower8)
#endif // QT_VERSION < 0x050000

aosk_checksum_sum_lower8::aosk_checksum_sum_lower8(QObject* parent)
    : CheckSumBase(aosk_checksum_and_lower8_type_name, parent)
{
    _init_target_bytes();
}

void aosk_checksum_sum_lower8::checksum(const int start_index,
                                 const int end_index,
                                 const QByteArray& frame,
                                 QByteArray msgkey_optional,
                                 QByteArray& crc_value)
{
    Q_UNUSED(msgkey_optional)

    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    crc_value.resize(1);
    int len = frame.size();
    Q_ASSERT(len != 0);
    // init crc accumulate
    int i0 = get_real_index(start_index, len);
    uint8_t crc_accumulate = static_cast<uint8_t>(frame.at(i0));
    // loop till the end index
    for (int i = i0 + 1, n = get_real_index(end_index, len); i <= n; ++i) {
        crc_accumulate += static_cast<uint8_t>(frame.at(i));
    }
    // return the lower8 and load to crc_value
    crc_value[0] = static_cast<char>(crc_accumulate);
}

void aosk_checksum_sum_lower8::test()
{

}

void aosk_checksum_sum_lower8::_init_target_bytes()
{
    this->target_bytes_ = 1;
}

aos::CheckSumBase* aosk_checksum_sum_lower8::create_plugin(QObject* parent)
{
    aosk_checksum_sum_lower8* t(new aosk_checksum_sum_lower8(parent));
    return t;
}
