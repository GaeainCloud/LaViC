#include "aosk_checksum_sum_based8.h"

#if QT_VERSION < 0x050000
Q_EXPORT_PLUGIN2(aosk_checksum_sum_based8, aosk_checksum_sum_based8)
#endif // QT_VERSION < 0x050000

aosk_checksum_sum_based8::aosk_checksum_sum_based8(QObject* parent)
    : CheckSumBase(aosk_checksum_sum_based8_type_name, parent)
    , sum_type_(0)
{
    _init_target_bytes();
}

void aosk_checksum_sum_based8::checksum(const int start_index,
                                        const int end_index,
                                        const QByteArray& frame,
                                        QByteArray msgkey_optional,
                                        QByteArray& crc_value)
{
    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    Q_UNUSED(msgkey_optional)
    crc_value.resize(1);
    int len = frame.size();
    Q_ASSERT(len != 0);
    // init crc accumulate
    int i0 = get_real_index(start_index, len);
    uint8_t crc_sum = static_cast<uint8_t>(frame.at(i0));
    // loop till the end index
    for (int i = i0 + 1, n = get_real_index(end_index, len); i <= n; ++i) {
        crc_sum += static_cast<uint8_t>(frame.at(i));
    }

    switch (this->sum_type_) {
    case 0: {
        // return the 8bit and load to crc_value
        crc_value[0] = static_cast<char>((crc_sum ^ 0xff) + 1);
        break;
    }
    }


}

void aosk_checksum_sum_based8::test()
{

}

void aosk_checksum_sum_based8::_init_target_bytes()
{
    this->target_bytes_ = 1;
}

aos::CheckSumBase* aosk_checksum_sum_based8::create_plugin(QObject* parent)
{
    aosk_checksum_sum_based8* t(new aosk_checksum_sum_based8(parent));
    return t;
}

void aosk_checksum_sum_based8::apply_settings(const QJsonObject settings)
{
    aos::PluginBase::set_settings(settings);

    this->sum_type_ = settings[sumbased8::sum_type].toInt();

}
