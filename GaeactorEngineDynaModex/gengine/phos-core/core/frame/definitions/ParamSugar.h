#ifndef PARAMSUGAR_H
#define PARAMSUGAR_H

#include <QObject>
#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

/**
 * @brief The ParamSugar class
 * 参数糖的直接定义
 *
 */
class LocalSeq;
class FrameEngineCore;
class AOS_KERNEL_CORE_EXPORT ParamSugar : public QObject
{
    Q_OBJECT
public:
    explicit ParamSugar(QObject *parent = nullptr);

    explicit ParamSugar(const ParamSugar* psgr, QObject *parent);

    ParamSugar& operator=(const ParamSugar& psgr);

    void from_json(QJsonObject jo);
    void to_json(QJsonObject& jo);

    /**
     * @brief to_user_interface
     * 构建用户接口Json数据体
     * @param jo
     * @param param_index，Json接口数据体索引，此索引可以方便开发者读取Json后，构建使用参数名称获得param_index的的映射表
     * @param engine
     */
    void to_user_interface(QJsonObject& jo, int param_index, aos::FrameEngineCore* engine);

    aos::ParamSugarType param_sugar_type() const;
    void set_param_sugar_type(const aos::ParamSugarType &param_sugar_type);

    QString value_extra() const;
    void set_value_extra(const QString &value_extra);

    QByteArray param_name() const;
    void set_param_name(const QByteArray &param_name);

    QString note() const;
    void set_note(const QString &note);

    QJsonObject schema() const;
    void set_schema(const QJsonObject &schema);

    QString display();

    /**
     * @brief apply_user_sugar
     * 专门处理user-assigned参数糖
     * @param jv
     * @param engine
     * @return
     */
    QByteArray apply_user_sugar(QJsonValue jv, aos::FrameEngineCore* engine);
    /**
     * @brief apply_non_user_sugar
     * 处理非user-assigned参数糖
     * @param engine
     * @return
     */
    QByteArray apply_non_user_sugar(aos::FrameEngineCore *engine);

    aos::SugarValueType sugar_value_type() const;
    void set_sugar_value_type(const aos::SugarValueType &sugar_value_type);

    double multiplier() const;
    void set_multiplier(double multiplier);

    QJsonObject build_enum_json(aos::FrameEngineCore* engine);

    bool global_seq() const;
    void set_global_seq(bool global_seq);

    /**
     * @brief subsugars_transient
     * utility object when making param sugar tree
     * Parameter1 --> ParamSugar1
     * Parameter1 --> SubParameter1 --> SubParamSugar1
     *            --> SubParameter2 --> SubParamSugar2
     *            --> SubParameter3 --> SubParamSugar3
     * thus deduced:
     * ParamSugar1 --> SubParamSugar1
     *             --> SubParamSugar2
     *             --> SubParamSugar3
     * SubParamSugar1,SubParamSugar2,SubParamSugar3 will stored in subsugars_transient
     */
    QList<aos::ParamSugar*> subsugars_transient;

private:

    aos::ParamSugarType param_sugar_type_;

    /**
     * @brief global_seq_
     * 如果类型是ParamSugarSeq，使用全局单例方式构建序号，否则使用当前sugar本地的序号
     */
    bool global_seq_ = true;

    /**
     * @brief localseq_
     */
    aos::LocalSeq* localseq_;

    // 如果类型是ParamSugarConst时，此处保存常数值，始终使用字符串保存明文值，也就是说
    // 使用十进制整数保存为字符串
    // 使用十进制浮点数保存为字符串
    // 使用Utf8保存正常字符串
    QString value_extra_;

    // multiplier_ 乘数，糖化参数输入后，需要与乘数相乘后，再写入报文
    double multiplier_;

    // the member variable below only applied to user assgnied param sugar
    QByteArray param_name_;
    QString note_;
    QJsonObject schema_;
    aos::SugarValueType sugar_value_type_;



};


/**
 * @brief The SugarPile class
 * 糖堆，用于糖化一系列保存于PayloadDef中的参数，详见Payload定义
 */
class AOS_KERNEL_CORE_EXPORT SugarPile : public QObject {
    Q_OBJECT
public:
    explicit SugarPile(QObject* parent = nullptr);

    void from_json(QJsonObject jo);
    void to_json(QJsonObject& jo);

    QByteArray name() const;
    void set_name(const QByteArray &name);

    QString note() const;
    void set_note(const QString &note);

    QMap<QByteArray, aos::ParamSugar *> sugars() const;
    void add_sugar(aos::ParamSugar* ps);
    void delete_sugar(QByteArray param_name);
    aos::ParamSugar* sugar_or_null(const QByteArray param_name) const;

private:

    // 面向用户又称作submode
    QByteArray name_; // sugar pile name
    QString note_; // sugar pile note

    // param_name (in ParameterDef) --> param sugar
    QMap<QByteArray, aos::ParamSugar*> sugars_;

};

}


#endif // PARAMSUGAR_H
