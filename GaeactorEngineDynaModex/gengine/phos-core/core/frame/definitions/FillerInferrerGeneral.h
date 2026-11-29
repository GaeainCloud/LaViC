#ifndef FILLERINFERRERGENERAL_H
#define FILLERINFERRERGENERAL_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"
#include "Filler.h"

namespace aos {

/**
 * @brief The Inferrer class
 * 一种变长度变量的填充器，通过推断方法，指定报文的总长度，推断出变长度变量的长度
 * 例如变长度字符串的传递就输入典型的长度推断型
 *
 */
class AOS_KERNEL_CORE_EXPORT InferrerGeneral : public Filler {

    Q_OBJECT

public:

    explicit InferrerGeneral(QObject* parent = nullptr);
    virtual void from_json(const QJsonObject& jo) override;
    virtual void to_json(QJsonObject& jo) override;

//    virtual int width(aos::ParamValuePack* ppvp, aos::FrameDef* fdef) override;
    virtual int width(aos::ParamValuePack* ppvp, aos::FrameEngineCore *engine) override;
    virtual int width(const QByteArray& framehex, aos::FrameEngineCore *engine) override;
//    virtual int width(aos::FrameDef *fdef) override;
    virtual int width(aos::FrameEngineCore *engine) override;
    virtual QJsonValue examplify(aos::FrameEngineCore* engine) override;
    virtual QJsonValue depict(int param_index, aos::FrameEngineCore *engine) override;
    virtual QByteArray apply_user_sugar(QJsonValue jv,aos::FrameEngineCore *engine) override;
    virtual void build_hint_target_segments(QByteArray framehex,
                                            aos::FrameEngineCore *engine,
                                            QByteArray& hint_segment,
                                            QByteArray& target_segment) override;

    virtual void init() override;
    virtual QByteArray default_value(aos::ParamValuePack* pvp, aos::FrameEngineCore* fengine) override;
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

    /**
     * @brief filling_param_name_
     * 这里只存储一个边长参数名称
     * 实际上此处的参数只能是一个，不能是列表
     */
    QByteArrayList filling_param_names_;

};


}

#endif // FILLERINFERRERGENERAL_H
