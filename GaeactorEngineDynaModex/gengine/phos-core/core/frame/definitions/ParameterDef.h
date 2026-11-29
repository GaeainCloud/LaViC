#ifndef VARIABLEBASE_H
#define VARIABLEBASE_H

#include <QObject>
#include "aos_kernel_global.h"
#include "aosk_core_export_global.h"

namespace aos {
class FrameDef;
class FrameEngineCore;
class ByteEnum;
class ByteEnumSet;
class CheckSumBase;
class ParamSugar;
class ParamValuePack;
class Filler;
class InterfaceItem;
class JsonSchemaValidator;
class AOS_KERNEL_CORE_EXPORT ParameterDef : public QObject
{
    Q_OBJECT
public:
//    explicit ParameterDef(FrameDef* frame_def, QObject *parent = nullptr);
    explicit ParameterDef(FrameEngineCore* frame_engine, QObject* parent = nullptr);

    explicit ParameterDef(const ParameterDef& paramdef, QObject *parent);

    ParameterDef& operator=(const ParameterDef& paramdef);

    long hash_index() const;

    void from_json(QJsonObject qjo);
    void to_json(QJsonObject& qjo);

    QByteArray name() const;

    QString note() const;

    /**
     * @brief width
     * 提取参数宽度，对于定长度参数，ppvp，fdef和engine参数都接受默认参数nullptr即可
     * 对于变长度参数，至少要提供fdef和engine之一，ppvp如果提供，则根据fdef或engine中查找到的filler，从ppvp中提取相应的参数
     * 如果ppvp为nullptr，则直接从fdef或engine中提取默认的宽度数据值返回width
     * @param ppvp
     * @param fdef
     * @param engine
     * @return
     */
//    int width(aos::ParamValuePack* ppvp = nullptr, aos::FrameDef* fdef = nullptr, aos::FrameEngineCore* engine = nullptr) const;
    int width(aos::ParamValuePack* ppvp = nullptr, aos::FrameEngineCore* engine = nullptr) const;
    int width_by_frame(QByteArray framehex, aos::FrameEngineCore* engine) const; // 从报文和报文引擎中获取当前参数宽度
    int width_original() const; // 获取类型原始宽度

    aos::ParamDataType type() const;

    QString unit() const;

    QJsonObject schema() const;

    double scale() const;

    QByteArray byte_enums_name() const;

    QSet<int> subset() const;

    void set_name(const QByteArray &name);

    void set_note(const QString &note);

    void set_width(int width);

    void set_type(const aos::ParamDataType &type);

    void set_unit(const QString &unit);

    void set_schema(const QJsonObject &schema);

    void set_scale(double scale);

    void set_byte_enums_name(const QByteArray &byte_enums_name);

    aos::ByteEnumSet* byte_enum_set();

    /**
     * @brief explain, 给定一个值，确定这个值的意思
     * @param value
     * @return
     */
    QString explain(const QByteArray& value);

    QByteArrayList byte_enum_set_values();

    void set_subset(const QSet<int> &subset);

    QByteArray enum_or_default_value();
    QString display_default_value() const;

    /**
     * @brief display
     * pdef的简单描述字符串
     * @return
     */
    QString display();

    QByteArray dfltval_or_zero_fill();

    QJsonValue dfltval_to_jsonvalue();

    qint64 dfltval_to_int();

    double dfltval_to_double();

//    void set_dfltval(const QByteArray &dfltval);
    void set_default_value(const QString &value);

    int dim() const;
    void set_dim(int dim);

    int order() const;
    void set_order(int order);

    QByteArray alias() const;
    void set_alias(const QByteArray &alias);

    FrameEngineCore *frame_engine() const;

    void set_frame_engine(FrameEngineCore *frame_engine);

    aos::ParamSugar *sugar() const;
    void set_sugar(aos::ParamSugar *sugar);

    QByteArray to_bytearray(int i);
    QByteArray to_bytearray(double d);

    aos::Endianness endianness() const;
    void set_endianness(const aos::Endianness &endianness);

    QJsonValue examplify(aos::FrameEngineCore* engine = nullptr);

    bool check_schema(QByteArray value, QString& error);

    bool is_sugar_value_type_conflicting_enum_type();

    QByteArray nameexport() const;
    void set_nameexport(const QByteArray &nameexport);

    bool dynamic_significant() const;
    void set_dynamic_significant(bool dynamic_significant);

private:

    QJsonValue bytearray_to_jsonvalue(QByteArray ba);

private:

    QByteArray dfltval() const;
    void init();

private:

    FrameEngineCore* frame_engine_;
//    FrameDef* frame_def_;

    /**
     * @brief endianness_ 端模式是参数定义本身的属性，参数的端模式通过FrameSegmentBase统一设定
     */
    aos::Endianness endianness_;

    QByteArray nameexport_;// 导出结构体参数名称
    QByteArray name_;      // 名称， 正式的名称，可能会比较长，不便于使用，但是能够充分体现变量意义
    QByteArray alias_;     // 别称，不具备唯一性，但是在包体中需要唯一，以便于可以得到唯一的索引
    QString note_;         // 描述
    int width_;            // 参数宽度，如果值为FRAME_SEGMENT_WIDTH_NOT_FIXED则为不固定宽度
    int dim_;              // 维度，同样的数据类型重复次数，延展成数组默认是1
    aos::ParamDataType type_;   // 数据类型
    QString unit_;         // 计量单位
    QJsonObject schema_;   // JsonSchema通常用于约束宽度和取值范围
    QByteArray dfltval_;   // 参数不关联枚举值时，默认值dfltval才会生效，否则默认值会选取枚举值中的第一个选项
    double scale_;         // 进率，当前表达数据乘以scale才是具备相应意义的数据
    int order_;
    QByteArray byte_enums_name_;// 枚举集合名称，留空表示没有枚举值
    aos::ParamSugar* sugar_;
    JsonSchemaValidator* validator_;
    bool dynamic_significant_;// 变动有效参数，报文中这个字段二进制发生变化，才视为有效变动，可以用来判断是否有必要将报文播放出去

};

class AOS_KERNEL_CORE_EXPORT ParameterDefEx : public QObject
{
    Q_OBJECT
public:
    explicit ParameterDefEx(aos::ParameterDef* pdef, QObject *parent = nullptr);

    void from_json(QJsonObject qjo);
    void to_json(QJsonObject& qjo);

    int byte_start_index() const;
    void set_byte_start_index(int byte_start_index);

    int param_index() const;
    void set_param_index(int param_index);

    aos::ParameterDef *pdef() const;
    void set_pdef(aos::ParameterDef *pdef);

    int width(QByteArray framehex, aos::FrameEngineCore* engine);

private:

    aos::ParameterDef* pdef_;

    int byte_start_index_;
    int param_index_;

};






}




#endif // VARIABLEBASE_H
