#ifndef PARAMETERENUMSET_H
#define PARAMETERENUMSET_H

#include <QObject>
#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

class ByteEnumSet;
class ByteEnum;
class BitBlockEnum;
//class AOS_KERNEL_CORE_EXPORT BitmaskAnyMatch : public QObject {
//    Q_OBJECT
//public:
//    explicit BitmaskAnyMatch(BitBlockEnum* bbe, QObject *parent = nullptr);
//    explicit BitmaskAnyMatch(const BitmaskAnyMatch& bbm, QObject* parent);
//    BitmaskAnyMatch& operator=(const BitmaskAnyMatch& bbm);

//    aos::BitBlockEnum *bbe() const;

//private:

//    aos::BitBlockEnum* bbe_;
//};

/**
 * @brief The BitBlockEnum class
 * 位枚举
 */
class AOS_KERNEL_CORE_EXPORT BitBlockEnum : public QObject {
    Q_OBJECT
public:
    explicit BitBlockEnum(QJsonObject json, ByteEnumSet* set, QObject *parent = nullptr);

    explicit BitBlockEnum(const BitBlockEnum& bbe, QObject* parent);

    BitBlockEnum& operator=(const BitBlockEnum& bbe);

    /**
     * @brief BitBlockEnum
     * @param category
     * @param bitmask_hex_text
     * @param match_size, e.g. 3, match = 0,1,2, with empty note
     * @param set
     * @param parent
     */
    explicit BitBlockEnum(QString category,
                          QByteArray bitmask,
                          int match_size,
                          ByteEnumSet* set, QObject *parent = nullptr);

    /**
     * @brief bitspan_note
     * return which bits are set with string note
     * @param start_index
     * @return
     */
    QString bitspan_note(int& start_index) const;

    void to_json(QJsonObject& jo);

    QByteArray bitmask() const;

    QList<int> mask_matches();

    QMap<int, QString> mask_map() const;

    /**
     * @brief mask_or_empty
     * @param match, match integer in mask map
     * @return
     */
    QString mask_or_empty(int match);

    /**
     * @brief set_mask
     * @param match
     * @param match_note
     */
    void set_mask(int match, QString match_note);

    QString category() const;

    QString display_mask_map();

    bool use_any_match() const;
    void set_use_any_match(bool use_any_match);

//    aos::BitmaskAnyMatch *anymatch() const;
//    void init_anymatch();

    QString anymatch_note() const;
    void set_anymatch_note(const QString &anymatch_note);

    int default_match() const;
    void set_default_match(int default_match);


private:

    /**
     * @brief bitmask_
     * bitmask to extract bits series from whole bytes
     */
    QByteArray bitmask_;
    /**
     * @brief mask_map_
     * 使用bitmask从整字节上mask取下来一段二进制数据，映射成整数后的具体意义
     * 例如从一段整字节上，mask去下00, 01, 10, 11四个数据，分别对应了mask_map
     * 中的0,1,2,3,四个值，这四个值都对应有不同的意义
     * match --> match note
     */
    QMap<int, QString> mask_map_;

    /**
     * @brief default_match_
     * the default match value for current bitblockenum
     */
    int default_match_ = 0;

    /**
     * @brief category_
     * category of bit enum
     */
    QString category_;

    /**
     * @brief set_
     * parent byte enum set
     */
    ByteEnumSet* set_;

    /**
     * @brief use_any_match_
     * 如果使用了anymatch，那么maskmap就会设定为空，因为此时不再是位枚举的形式做意义解析
     * 而是直接使用若干位提取出来，映射成整数的方式，做意义解析
     * 一般超过2^5的位枚举值就会损失位枚举的便利性，此时位枚举一般是若干个比特位联合形成
     * 整数共同表示一个值，注意这个整数值可能并不能形成标准的整数形式
     * e.g.
     * bitmask提取了一个32位整数的第11位-25位（共15位），作为存储器大小的数据解析，那么
     * bitmask就会提取第11位-25位的比特位，然后将此15位参数作为解析为整数进行数据转换。
     */
    bool use_any_match_;

    /**
     * @brief anymatch_note_
     * 任意比配时使用的说明文字
     */
    QString anymatch_note_;

//    /**
//     * @brief any_match_map_
//     * anymatch提取出来的整数，如果不是默认的参数映射关系，需要将数据的说明展示出来
//     */
//    QMap<int, QString> any_match_map_;

};


/**
 * @brief The ByteEnum class
 * 整字节枚举
 */
class AOS_KERNEL_CORE_EXPORT ByteEnum : public QObject {
    Q_OBJECT
public:
    explicit ByteEnum(QJsonObject json, ByteEnumSet* set, QObject *parent = nullptr);

    explicit ByteEnum(const ByteEnum& be, QObject* parent);

    ByteEnum& operator=(const ByteEnum& be);

    QByteArray bytes() const;
    QString note() const;

    QString display();

    void to_json(QJsonObject& jo);

    QString category() const;

    void set_note(const QString &note);

private:
    QByteArray bytes_;
    QString note_;
    QString category_;
    ByteEnumSet* set_;
};

class FrameDef;
class AOS_KERNEL_CORE_EXPORT ByteEnumSet : public QObject
{
    Q_OBJECT
public:
    explicit ByteEnumSet(FrameDef* frame, QObject *parent = nullptr);

    explicit ByteEnumSet(const aos::ByteEnumSet& bes, QObject *parent);

    ByteEnumSet& operator=(const ByteEnumSet& bes);

    void from_json(QJsonObject jo);
    void to_json(QJsonObject& jo);

    int width() const;

    bool by_bits() const;

    bool has_byte_enum(const QByteArray& byte_enum_or_null);

    QByteArray name() const;
    QString note() const;

    QByteArrayList byte_enum_keys();
    aos::ByteEnum* byte_enum_or_null(const QByteArray& keyedname);

    QByteArrayList bit_enum_bitmasks();
    /**
     * @brief bit_enum_bitmasks_sorted_by_start_bit
     * @param bitmask_bitspan_note
     * @return
     */
    QByteArrayList bit_enum_bitmasks_sorted_by_start_bit(QMap<QByteArray, QString>& bitmask_bitspan_note);

    aos::BitBlockEnum* bit_enum_by_bitmask_or_null(const QByteArray& bitmask);
    int bit_enum_index_by_bitmask(const QByteArray& bitmask);

    void set_name(const QByteArray &name);
    void set_note(const QString &note);
    void set_width(int width);
    void set_by_bits(bool by_bits);

    void add_byte_enum(aos::ByteEnum* be);
    void add_bit_enum(aos::BitBlockEnum* bbe);

    void delete_byte_enum(const QByteArray& byte_enum_bytes);
    void delete_bit_enum(const QByteArray& bitmask);

    QString explain(const QByteArray& value);

    FrameDef *frame_def() const;

    QByteArray byte_enum_by_default() const;
    /**
     * @brief set_byte_enum_by_default
     * 设定默认枚举值，生成报文时会自动填写默认枚举值作为报文参数
     * @param byte_enum_by_default
     */
    void set_byte_enum_by_default(const QByteArray &byte_enum_by_default);

    QByteArray get_byte_enum_by_default_or_1st_enum();

    /**
     * @brief build_selections
     * combobox控件绑定EnumSet作为后台模型时，调用此函数作为选项和后台data数据
     * @return
     */
    QMap<QByteArray, QString> build_selections();

    /**
     * @brief is_condition_byte_key
     * 可以检查当前的bytekey是否为payload条件触发bytekey
     * @param byte_key
     * @return
     */
//    bool is_marked_as_byte_key_unused(QByteArray byte_key);

    /**
     * @brief auto_generate_all_1_bit_enums
     */
    void auto_generate_all_1_bit_enums();

    /**
     * @brief is_used_as_msgkey_part
     * check if the current enum is used as msgkey part
     * @return
     */
//    bool is_used_as_msgkey_part();

private:

    QByteArray name_;  // 其他位置引用枚举集合时使用此关键字名称
    QString note_;
    int width_;          // 所有枚举值共享宽度
    bool by_bits_;

    QByteArray byte_enum_by_default_; // 默认枚举值

    FrameDef* frame_def_;
    // enum byte array to byte enum
    QMap<QByteArray, aos::ByteEnum*> byte_enums_;  // by_bits_=false时生效
    // bitmask -> bit enum description
    QMap<QByteArray, aos::BitBlockEnum*> bit_enums_;  // by_bits_=true时生效
};
}


#endif // PARAMETERENUMSET_H
