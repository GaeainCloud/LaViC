#include "aosk_checksum_xor_lower8.h"

#if QT_VERSION < 0x050000
Q_EXPORT_PLUGIN2(aosk_checksum_xor_lower8, aosk_checksum_xor_lower8)
#endif // QT_VERSION < 0x050000

aosk_checksum_xor_lower8::aosk_checksum_xor_lower8(QObject* parent)
    : CheckSumBase(aosk_checksum_xor_lower8_type_name, parent)
{
    _init_target_bytes();
}

void aosk_checksum_xor_lower8::checksum(const int start_index,
                                        const int end_index,
                                        const QByteArray &frame,
                                        QByteArray msgkey_optional,
                                        QByteArray &crc_value)
{
    Q_UNUSED(msgkey_optional)

    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    crc_value.resize(1);
    int len = frame.size();
    Q_ASSERT(len != 0);
    uint8_t crc_accumulate = static_cast<uint8_t>(frame.at(start_index));
    for (int i = get_real_index(start_index+1, len), n = get_real_index(end_index, len); i <= n; ++i) {
        crc_accumulate ^= frame.at(i);
    }
    crc_value[0] = static_cast<char>(crc_accumulate);
}

aos::CheckSumBase* aosk_checksum_xor_lower8::create_plugin(QObject* parent)
{
    aosk_checksum_xor_lower8* t(new aosk_checksum_xor_lower8(parent));
    return t;
}

void aosk_checksum_xor_lower8::test()
{

    // apply test settings
    QString settings = R"(
    {
        "checksumStartIndex": -1,
        "checksumWidth": 1,
        "enabled": true,
        "endIndexToCheck": -2,
        "plugin": "aosk_checksum_xor_lower8",
        "startIndexToCheck": 3
    })";

    auto checksum_jo = aos::AosKernelCommon::string_to_json_object(settings);
    auto get_real_index = [](int index, int length){
        return aos::AosKernelCommon::get_real_index(index, length);
    };
    auto verifier = [&checksum_jo, get_real_index, this](const QByteArray& frame){

        auto length = frame.size();
        auto cstart = get_real_index(checksum_jo["checksumStartIndex"].toInt(), length);
        auto cwidth = checksum_jo["checksumWidth"].toInt();
        auto start = get_real_index(checksum_jo["startIndexToCheck"].toInt(), length);
        auto end = get_real_index(checksum_jo["endIndexToCheck"].toInt(), length);

        QByteArray result;
        this->checksum(start, end, frame, QByteArray(), result);

        Q_ASSERT(result.size() == 1);
        Q_ASSERT(result[0] == frame.back());
        Q_ASSERT(this->verify(start, end, cstart, cwidth, frame, QByteArray()));
    };

    QByteArray simple_frame1 = QByteArray::fromHex("a055c1300000000a003a");
    QByteArray simple_frame2 = QByteArray::fromHex("a055c1100000002200610d805858015e4008068ef7bd453e400000342df23f7f40db");

    verifier(simple_frame1);
    verifier(simple_frame2);

}

void aosk_checksum_xor_lower8::_init_target_bytes()
{
    this->target_bytes_ = 1;
}
