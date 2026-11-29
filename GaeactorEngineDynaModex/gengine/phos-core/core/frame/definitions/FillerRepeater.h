#ifndef FILLERREPEATER_H
#define FILLERREPEATER_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"
#include "Filler.h"

namespace aos {


/**
 * @brief The Repeater class
 * 一种变长度变量的填充器，指定一组已知宽度的变量作为循环节，循环一定次数后填充到不定长参数中
 * 最常见的情况就是包含一个结构体数组，例如包含有若干个经纬高坐标的数组
 *
 */
class FrameEngineCore;
//class FrameDef;
class AOS_KERNEL_CORE_EXPORT Repeater : public Filler {
    Q_OBJECT

public:

    explicit Repeater(QObject* parent = nullptr);
    virtual void from_json(const QJsonObject& jo) override;
    virtual void to_json(QJsonObject& jo) override;

//    virtual int width(aos::ParamValuePack* ppvp, aos::FrameDef* fdef) override;
    virtual int width(aos::ParamValuePack* ppvp, aos::FrameEngineCore *engine) override;
    virtual int width(const QByteArray& framehex, aos::FrameEngineCore *engine) override;
//    virtual int width(aos::FrameDef *fdef) override;
    virtual int width(aos::FrameEngineCore *engine) override;
    virtual QJsonValue examplify(aos::FrameEngineCore* engine) override;
    virtual QJsonValue depict(int param_index, aos::FrameEngineCore *engine) override;
    virtual QByteArray apply_user_sugar(QJsonValue jv, aos::FrameEngineCore *engine) override;
    virtual void build_hint_target_segments(QByteArray framehex,
                                            aos::FrameEngineCore *engine,
                                            QByteArray& hint_segment,
                                            QByteArray& target_segment) override;

    virtual void init() override;
    virtual QByteArray default_value(aos::ParamValuePack* ppvp, aos::FrameEngineCore* fengine) override;
    virtual QJsonValue parse(const QByteArray &framehex, aos::FrameEngineCore *engine) override;
    virtual void interface(QList<aos::InterfaceItem *> &iitems,
                           int depth0,
                           int &index,
                           QByteArray framehex,
                           aos::FrameEngineCore *engine) override;

    virtual QByteArrayList filler_aux_params() override;
    virtual void set_filling_aux_params(QByteArrayList bal) override;

    virtual void rename_parameters_in_filler(QByteArray fromba, QByteArray toba) override;

private:

    int _repeat_cycles(aos::ParamValuePack *ppvp);
    int _repeat_cycles(const QByteArray &framehex, aos::FrameEngineCore *engine);
    int _repeat_cycles(aos::FrameEngineCore *engine);
//    int _repeat_cycles(aos::FrameDef *fdef);


private:

    /**
     * @brief repeat_cycle_param_names_
     * 重复循环节参数名称序列，表征此参数会通过此序列不断重复从而填满目标变长度区域
     */
    QByteArrayList repeater_cycle_param_names_;

};

}

#endif // FILLERREPEATER_H
