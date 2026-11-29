#include "CheckSumBase.h"

aos::CheckSumBase::CheckSumBase(const QString &plugin_name, QObject *parent)
    : PluginBase(plugin_name, parent)
{
}

void aos::CheckSumBase::apply_settings(const QJsonObject settings)
{
    Q_UNUSED(settings)
}

void aos::CheckSumBase::update(const int start_index,
                                   const int end_index,
                                   const int checksum_start_index,
                                   const int checksum_width,
                                   QByteArray &frame,
                                   QByteArray msgkey)
{
    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    QByteArray crc_value;
    checksum(start_index,
             end_index,
             frame,
             msgkey,
             crc_value);

    Q_ASSERT(crc_value.size() == checksum_width);

    int len = frame.size();
    for (int iw = 0; iw < checksum_width; ++iw) {
        frame[get_real_index(checksum_start_index + iw, len)] = crc_value.at(iw);
    }
//    frame[len - 2] = crc_value.at(0);
//    frame[len - 1] = crc_value.at(1);
}

bool aos::CheckSumBase::verify(const int start_index,
                               const int end_index,
                               const int checksum_start_index,
                               const int checksum_width,
                               const QByteArray &frame,
                               QByteArray msgkey_optional)
{
    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    static QByteArray crc_in_frame;
    QByteArray crc_value;
    checksum(start_index,
             end_index,
             frame,
             msgkey_optional,
             crc_value);

    int len = frame.size();

    crc_in_frame.resize(checksum_width);
    for (int iw = 0; iw < checksum_width; ++iw) {
        crc_in_frame[iw] = frame.at(get_real_index(checksum_start_index + iw, len));
    }

    return crc_value == crc_in_frame;
}

int aos::CheckSumBase::target_bytes() const
{
    return target_bytes_;
}

