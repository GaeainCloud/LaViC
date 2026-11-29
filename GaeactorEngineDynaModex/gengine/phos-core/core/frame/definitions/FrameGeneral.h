#ifndef FRAMEGENERAL_H
#define FRAMEGENERAL_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

class CheckSumSettings;
class Filler;
class AOS_KERNEL_CORE_EXPORT FrameGeneral : public QObject {
    Q_OBJECT
public:
    explicit FrameGeneral(QObject* parent = nullptr);

    virtual void from_json(QJsonObject jo);
    virtual void to_json(QJsonObject& jo);

    QString signature() const;
    QString note() const;
    QString name() const;

    void set_name(const QString &name);
    void set_note(const QString &note);
    void reset_signature(const QString& signature);

    int frame_length_fixed() const;
    void set_frame_length_fixed(int frame_length_fixed);

    QVector<int> stable_param_start_byte_indices() const;
    void set_stable_param_start_byte_indices(const QVector<int> &stable_param_start_byte_indices);
    void clear_stable_param_start_byte_indices();

    void add_checksum_settings(aos::CheckSumSettings* c);
    void delete_checksum_settings(QByteArray param_name, QByteArray matchingmsgkey);
    void delete_checksum_settings(QByteArray param_name);
    aos::CheckSumSettings* checksum_setting_or_null(QByteArray param_name, QByteArray matchingmsgkey);


    void add_filler(aos::Filler* filler);
    void delete_filler(QByteArray filler_name);

    QList<aos::CheckSumSettings *> checksums_ordered() const;

    QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings*>> checksums() const;
    QMap<QByteArray, aos::Filler *> fillers() const;
    QByteArrayList filler_names() const;

    aos::Filler* filler_or_null(const QByteArray& filler_name);

    /**
     * @brief filler_by_target_param_or_null
     * 根据filler的target查找filler
     * @param filler_target_param, filler绑定的变长度参数的名称
     * @return
     */
    aos::Filler* filler_by_target_param_or_null(const QByteArray filler_target_param);

    QString payload_range_indices_str() const;
    void set_payload_range_indices(const QString indices);
    void set_payload_range_indices(const QVector<int> &payload_range_indices);
    QVector<int> payload_range_indices();

    /**
     * @brief multiple_msgkeypart
     * @return
     */
    bool is_multiple_msgkeypart();

    /**
     * @brief rename_checksum_parameter_name
     * 给checksum中的参数重命名
     * @param fromba
     * @param toba
     */
    void rename_checksum_parameter_name(QByteArray fromba, QByteArray toba);

    /**
     * @brief rename_fillter_parameter_name
     * 给filler中的参数重命名
     * @param fromba
     * @param toba
     */
    void rename_fillter_parameter_name(QByteArray fromba, QByteArray toba);

private:

    QString signature_;
    QString name_;
    QString note_;

    int frame_length_fixed_;

    /**
     * @brief stable_param_start_byte_indices_
     * 用于描述稳定参数所在全部索引，往往用于构建msgkey使用，例如：4,5,6表示第5,6,7三个字节是稳定参数
     * 注意，此参数序列有顺序约定，如果是6,5,4，则在报文提取时，会按照7,6,5的顺序提取字节构成所需的msgkey
     */
    QVector<int> stable_param_start_byte_indices_;

    /**
     * @brief payload_range_indices_
     * 用于描述payload覆盖范围的索引，通常由其实索引和结束索引构成，例如：3，-2，表示从第4字节到倒数第2字节是payload
     */
    QVector<int> payload_range_indices_;

    /**
     * @brief checksums_
     * 校验插件
     *      msgkey -->   parameter  -->   check sum settings
     */
    QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings*>> checksums_;

    /**
     * @brief fillers_
     * 填充器名称向填充器映射的列表
     * filler name --> filler
     */
    QMap<QByteArray, aos::Filler*> fillers_;
};


}



#endif // FRAMEGENERAL_H
