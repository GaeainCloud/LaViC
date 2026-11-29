#ifndef PAYLOADDEF_H
#define PAYLOADDEF_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"
#include "FrameDefSegmentBase.h"

namespace aos {

class SugarPile;
class AOS_KERNEL_CORE_EXPORT PayloadDef : public FrameDefSegmentBase
{
    Q_OBJECT
public:
    explicit PayloadDef(FrameDef* frame_def, QObject *parent = nullptr);

    void from_json(QJsonObject jo);
    void to_json(QJsonObject& jo);

    QString signature() const;

    aos::PayloadDirection direction() const;
    void set_direction(const aos::PayloadDirection &direction);

    bool match_condition(const aos::ParameterValueMap& candidates);
    bool has_condition(const QByteArray& keyed_param_name, const QByteArray& trigger_enum);
    bool has_condition(const QByteArray& keyed_param_name);

    /**
     * @brief conditioned_params
     * 返回当前payload触发的全部参数名称，一般一个PayloadDef只有一个条件参数，但是不排除有复杂Payload的情况
     * @return
     */
    QByteArrayList conditioned_params();

    QString condition_display(bool simplified = false);

    QString select_display();
    QString select_display_inverse();

    bool conditions_empty();
    aos::ParameterValueMap conditions() const;

    void add_condition(const QByteArray param_name, const QByteArray trigger_enum);
    void delete_condition(const QByteArray param_name);

    void set_conditions(const aos::ParameterValueMap &conditions);

    /**
     * @brief sorting_msgkey_pack
     * 构建payload排序依据的函数
     * @return
     */
    QByteArray sorting_msgkey_pack() const;

    QMap<QByteArray, aos::SugarPile*> sugarpiles() const;
    void add_sugar_pile(aos::SugarPile* sp);
    void delete_sugar_pile(const QByteArray sp_name);
    aos::SugarPile* sugarpile_or_null(const QByteArray sp_name);
    void rename_sugarpile(const QByteArray old_sp_name, const QByteArray new_sp_name);

    QByteArray hot_param() const;
    void set_hot_param(const QByteArray &hot_param);

    void add_filler(QByteArray filler_name);
    void remove_filler(QByteArray filler_name);
    QByteArrayList filler_names() const;
    void set_fillers(QByteArrayList filler_names);
    void clear_fillers();

    bool is_using_fillers();

    void rename_param(const QByteArray& from, const QByteArray& to);
    void rename_condition_param_name(const QByteArray& from, const QByteArray& to);

    int get_param_max_order();

private:

    /**
     * @brief conditions_
     * param name -> trigger enum value
     * msgkeyed related condition triggers
     */
    aos::ParameterValueMap conditions_;
    aos::PayloadDirection direction_;
    QString signature_;

    /**
     *
     * @brief hot_param_, 热参数
     * 用于判定sugarpile是否被选出的参数，如果没有热参数被选出，则使用默认参数
     * 热参数在报文包含子级模式的时候非常有用，例如mavlink中MAV_CMD的报文，在msgkey已经确定(报文格式)虽然已经确认下来的时候
     * 但是报文结构具体每个参数的意义，跟MAV_CMD的值有关，例如MAV_CMD==16时，后续的param1,param2,param3,param3,paramx,
     * paramy,paramz的值表达的意思, 与MAV_CMD==17时，后续的param1,param2,param3,param3,paramx,paramy,paramz的值表
     * 达的存在差别，此时MAV_CMD参数就是热参数，热参数决定了报文参数的嵌入的第二层参数意义
     *
     */
    QByteArray hot_param_name_;

    /**
     *
     * @brief sugarpile_, 参数糖堆
     * 糖堆，用于糖化一系列保存于PayloadDef中的参数，
     *
     * 每个糖堆都有自己的名字，下面的糖堆映射就是通过糖堆名字和糖堆进行的映射
     * 糖堆可以为空，此时使用参数定义中默认的参数糖
     * 如果糖堆不为空，则应该使用糖堆
     *
     * 糖堆也不是每个参数都糖化，糖堆只糖化一部分ParameterDef
     *
     * 糖堆只有在用户输入数据时，糖化机制才生效
     * 糖化机制用于
     * （1）帮助用户快速输入参数后生成报文，函数Function处理的依旧是二进制报文
     * （2）帮助用户识别服务输出数据的排布顺序
     *
     *
     */
    // sugarpile name --> sugarpile
    QMap<QByteArray, aos::SugarPile*> sugarpiles_;

    /**
     * @brief filler_names_
     * payload所关联的填充器
     */
    QByteArrayList filler_names_;


};

}
#endif // PAYLOADDEF_H
