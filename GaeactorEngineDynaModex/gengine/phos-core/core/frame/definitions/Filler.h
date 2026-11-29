#ifndef FILLER_H
#define FILLER_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

class ParamValuePack;
class FrameDef;
class FrameEngineCore;
class InterfaceItem;
class AOS_KERNEL_CORE_EXPORT Filler : public QObject {
    Q_OBJECT
public:
    explicit Filler(QObject* parent = nullptr);

    virtual void from_json(const QJsonObject& jo);
    virtual void to_json(QJsonObject& jo);

//    virtual int width(aos::ParamValuePack* ppvp, aos::FrameDef* fdef) = 0;
    virtual int width(aos::ParamValuePack* ppvp, aos::FrameEngineCore* engine) = 0;
    virtual int width(const QByteArray& framehex, aos::FrameEngineCore* engine) = 0;
//    virtual int width(aos::FrameDef* fdef) = 0;
    virtual int width(aos::FrameEngineCore* engine) = 0;
    /**
     * @brief examplify
     * 提取Filler描述的参数的Json举例
     * @param engine
     * @return
     */
    virtual QJsonValue examplify(aos::FrameEngineCore* engine) = 0;
    /**
     * @brief depict
     * 提取Filler接口的参数糖描述
     * @param param_index 参数索引
     * @param engine
     * @param sgr
     * @return
     */
    virtual QJsonValue depict(int param_index, aos::FrameEngineCore* engine) = 0;
    virtual QByteArray apply_user_sugar(QJsonValue jv, aos::FrameEngineCore* engine) = 0;
    /**
     * @brief reparse，将filler对应的二进制报文中的一部分翻译为QJsonValue
     * @param framehex, 二进制完整
     * @param engine
     * @return
     */
    virtual QJsonValue parse(const QByteArray& framehex, aos::FrameEngineCore* engine) = 0;

    virtual void interface(QList<aos::InterfaceItem*>& iitems,
                           int depth0,
                           int& index,
                           QByteArray framehex,
                           aos::FrameEngineCore *engine) = 0;

    virtual void build_hint_target_segments(QByteArray framehex,
                                            aos::FrameEngineCore* engine,
                                            QByteArray& hint_segment,
                                            QByteArray& target_segment) = 0;

    virtual QByteArray default_value(aos::ParamValuePack* pvp, aos::FrameEngineCore* fengine) = 0;

    virtual void init() = 0;

    aos::FillerType filler_type() const;
    void set_filler_type(const aos::FillerType &filler_type);

    QByteArray filler_hint_param() const;
    void set_filler_hint_param(const QByteArray &filler_hint_param);

    QByteArray filler_target_param_name() const;
    void set_filler_target_param_name(const QByteArray &filler_target_param_name);
    void clear_filler_target_param_name();

    static aos::FillerType filler_type(const QJsonObject& jo);

    QByteArray filler_name() const;
    void set_filler_name(const QByteArray &filler_name);

    virtual QByteArrayList filler_aux_params() = 0;
    virtual void set_filling_aux_params(QByteArrayList bal) = 0;

    virtual void rename_parameters_in_filler(QByteArray fromba, QByteArray toba);

    aos::FillerHintParamType filler_hint_param_type() const;
    void set_filler_hint_param_type(const aos::FillerHintParamType &filler_hint_param_type);

protected:

    void rename(QByteArray& parameter, QByteArray fromba, QByteArray toba);

private:

    aos::FillerType filler_type_;

    /**
     * @brief filler_name_
     * 填充器名称
     */
    QByteArray filler_name_;

    /**
     * @brief filler_hint_param_
     * filler_hint_param_type_ 是 FillerHintFramaParam类型时
     * 标定报文长度的变量名称，此名称对应变量必须是正整数类型
     * 重复次数标定变量名称，此名称必须是正整数类型
     * filler_hint_param_type_ 是 FillerHintConstCycle类型时
     * 参数中直接存储了重复循环段的重复次数
     */
    QByteArray filler_hint_param_;

    /**
     * @brief filler_hint_param_type_
     * 此参数标定了filler hint参数的类型
     */
    aos::FillerHintParamType filler_hint_param_type_;

    /**
     * @brief filler_target_param_name_
     * 填充器要在哪个目标参数上生效
     * filler删除绑定的参数名称后，是可以独立存在并复用给其他参数的
     */
    QByteArray filler_target_param_name_;

};

}

#endif // FILLER_H
