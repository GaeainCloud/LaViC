#ifndef CHECKSUMSETTINGS_H
#define CHECKSUMSETTINGS_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

class CheckSumBase;
class AOS_KERNEL_CORE_EXPORT CheckSumSettings : public QObject {
    Q_OBJECT
public:
    explicit CheckSumSettings(QObject* parent = nullptr);

    virtual void from_json(QJsonObject jo);
    virtual void to_json(QJsonObject& jo);

    int priority() const;
    int start_index() const;
    int end_index() const;
    QByteArray param_checksummed() const;

    void set_priority(int priority);
    void set_start_index(int start_index);
    void set_end_index(int end_index);
    void set_param_checksummed(const QByteArray &param_checksummed);

    QString checksum_plugin_name() const;
    void set_checksum_plugin_name(const QString &checksum_plugin_name);

    aos::CheckSumBase* get_checksum_plugin_or_null();

    aos::Endianness endianness() const;
    void set_endianness(const aos::Endianness &endianness);

    void rename_parameter_checksummed(QByteArray fromba, QByteArray toba);

    QJsonObject checksum_settings_jo() const;
    void set_checksum_settings_jo(const QJsonObject &checksum_settings_jo);

    QByteArray matching_msgkey() const;
    QString matching_msgkey_display() const;
    void set_matching_msgkey(const QByteArray &matching_msgkey);

private:

    int priority_;

    int start_index_;
    int end_index_;

    aos::Endianness endianness_;

    /**
     * @brief matching_msgkeys_
     * 校验只发生在特定的msgkey匹配的时候，留空表示通配任意的msgkey
     */
    QByteArray matching_msgkey_;

    QByteArray param_checksummed_;
    QString checksum_plugin_name_;

    aos::CheckSumBase * temp_checksum_plugin_;

    QJsonObject checksum_settings_jo_;
};

}


#endif // CHECKSUMSETTINGS_H
