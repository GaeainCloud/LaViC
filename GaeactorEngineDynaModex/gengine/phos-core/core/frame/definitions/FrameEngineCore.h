#ifndef FRAMEENGINECORE_H
#define FRAMEENGINECORE_H

#include <QObject>
#include "aosk_core_export_global.h"
#include "aos_kernel_global_base.h"
#include "aos_kernel_global_common.h"
#include "aos_kernel_global_frama.h"

namespace aos {

class ParameterParcel;
class ParameterDef;
class ParameterDefEx;
class ParamValuePack;
class ByteEnumSet;
//class FrameDef;
class CheckSumSettings;
class SugarPile;
class ParamSugar;
class Filler;
class InterfaceItem;
//class MsgkeyPartDetails;

/**
 * @brief The FrameEngineCore class
 *
 *
 *
 * 注意不要向FrameEngineCore中添加任何信号和槽函数
 * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
 *
 *
 */
class AOS_KERNEL_CORE_EXPORT FrameEngineCore : public QObject
{
    Q_OBJECT
public:
    explicit FrameEngineCore(QObject *parent);

    void from_json(QJsonObject jo);
    void to_json(QJsonObject& jo);

    /**
     * @brief preload_keyed_name 从 engine.json中预读取keyedName字段
     * @param engine_jo
     * @param keyed_name
     * @param timestamp_of_lastmodified
     * @return
     */
    static void preload_keyed_name(QJsonObject engine_jo,
                                   QString& keyed_name,
                                   qint64& timestamp_of_lastmodified);

    /**
     * @brief depict_user_interface 提供用户接口描述
     * @return 返回用户描述接口的Json描述
     */
    QJsonArray list_user_frame_templates();


    /*
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */

    /*
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */


    /**
     * @brief init_and_depict_user_interface
     * 本操作是init_user_interfaces的子操作
     * @param msgkey
     * @param user_sugar_only，用户参数糖只更新用户参数糖, 这里提取参数，user_sugar_only = false,
     *  就会将所有类型的参数糖(包含用户参数糖的很多种参数糖)都增加到用户参数糖中,
     *  在极特殊的调试环境下会将user_sugar_only = false，一般设定为 true
     * @return
     */
    QJsonObject init_and_depict_user_interface(QByteArray msgkey, bool user_sugar_only);

    /**
     * @brief init_user_interfaces,
     * 描述用户接口所用的函数，用户使用Frama引擎生成报文时，使用此函数可以将生成报文的诱导Json的每个字段的意义详细描述一下
     * 其中最关键的部分，就是初始化两个数据结构: submoded_user_sugar_cache_map_ 和 submoded_full_sugar_cache_map_
     * @param user_sugar_only, 兼容性问题，一般设定为true
     */
    void init_and_depict_user_interfaces(bool user_sugar_only);

    /**
     * @brief examplify_user_interface
     * 针对报文msgkey和子模式，举例用户接口，注意，不论是输入还是输出接口都可用此函数
     * @param msgkey
     * @param submodes
     * @return
     */
    QJsonObject examplify_user_interface(QByteArray msgkey, QByteArrayList submodes);

    /**
     * @brief examplify_user_sugars
     * 针对报文msgkey和子模式，举例用户接口，注意，不论是输入还是输出接口都可用此函数
     * @param msgkey
     * @param submodes
     * @return
     */
    QJsonArray examplify_user_sugars(QByteArray msgkey, QByteArrayList submodes);

    /**
     * @brief examplify_user_sugars
     * 针对报文msgkey和子模式，举例用户接口，注意，不论是输入还是输出接口都可用此函数
     * @param msgkey
     * @param submodes
     * @param params_ordered, 返回的QMap中的keys是没有顺序的，顺序存储在params_ordered中
     * @return
     */
    QMap<QString, QJsonValue> examplify_user_sugars(QByteArray msgkey, QByteArrayList submodes, QStringList& params_ordered);

    /**
     * @brief generate_interface_items
     * 生成接口项顺次列表
     * @param frame，参考报文，可以为空
     * @param msgkey，消息键
     * @param submodes，子模式
     * @return
     */
    QList<aos::InterfaceItem*> generate_interface_items(QByteArray frame, QByteArray msgkey, QByteArrayList submodes);
    QJsonArray generate_interface_items_by_json(QByteArray frame, QByteArray msgkey, QByteArrayList submodes);


    /*
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */


    /**
     * @brief generate_user_output_by_frame -----------------二进制报文 ---> 用户可读Json-----------------
     * 将报文数据解析成用户可用的数据
     * @param framehex
     * @param user_output
     * @return
     */
    aos::FrameEngineReturnType generate_user_output_by_frame(const QByteArray &framehex, QJsonObject& user_output);

    /**
     * @brief generate_params_jsonarray_by_frame
     * 通过二进制报文，转化成用户糖化的参数JsonArray:
     * e.g.
     * [
            1,
            1,
            0,
            0,
            0,
            0,
            305327071,
            1036190050,
            45,
            2,
            "1000",
            1,
            1,
            "03",
            0,
            1
        ]
     *
     * @param framehex
     * @param paramsja
     * @return
     */
    aos::FrameEngineReturnType generate_user_sugared_params_jsonarray_by_frame(QByteArray framehex, QJsonArray& paramsja);

    /**
     * @brief generate_one_user_input_jo_by_frames
     * 通过二进制报文，转化成用户输入JsonObject:
     * 这个JsonObject需要组装起来后，构成连续的UserInput Json Array
     * e.g.
     * {
     *     "msgkey": "14",
     *     "params": [
     *         [
     *             1,
     *             1,
     *             0,
     *             0,
     *             0,
     *             "AAAAAAAAAAAAAAAA"
     *         ], ---> 这部分数据通过generate_user_sugared_params_jsonarray_by_frame生成
     *         [
     *             1,
     *             1,
     *             0,
     *             0,
     *             0,
     *             "AAAAAAAAAAAAAAAA"
     *         ]
     *     ],
     *     "submodes": [
     *     ]
     * }
     *
     * @param msgkeyhexref
     * @param mk_state_index, the search state index matching the order
     * @param frameshex, all frames should hold the same msgkey as msgkeyhexref
     * @param inputjo
     * @return
     */
    aos::FrameEngineReturnType generate_one_user_input_jo_by_frames(QByteArray msgkeyhexref,
                                                                    int mk_state_index,
                                                                    QByteArrayList frameshex,
                                                                    QJsonObject& inputjo);


    /**
     * @brief generate_frame_from_user_input  -----------------用户可读Json ---> 二进制报文-----------------
     * 两个版本的generate_frame_from_user_input函数，
     *
     * --参数少的版本内部使用了参数多的版本--
     * 参数少的构建了参数多的版本所需要的缺失参数
     *
     * @param user_input
     * @param index,
     * 一个user_input的params参数是一个数组，这个数组一一对应的可以生成若干个报文，index描述将要使用哪个生成报文，默认参数为0。
     * 例如，如果params是一个维度为3，表明此函数可以按照顺序生成三个二进制报文。
     * @param ppvp
     * @param error
     * @return
     *
     * user_input举例
     * e.g.1
     * {
     *              "msgkey" : "2c",
     *              "submodes" : ["waypoints-upload"],
     *              "params" : [6]
     * }
     * e.g.2
     * {
     *      "msgkey" : "49",
     *      "submodes" : ["waypoints-upload"],
     *      "params" : [
     *          [
     *              3,
     *              30.5441606,
     *              103.6412536,
     *              449
     *          ],  // 对应param_index 0， 独立生成一个二进制报文
     *          [
     *              3,
     *              30.5441606,
     *              103.6412536,
     *              449
     *          ],  // 对应param_index 1， 独立生成一个二进制报文
     *          [
     *              3,
     *              30.5441606,
     *              103.6412536,
     *              449
     *          ],  // 对应param_index 2， 独立生成一个二进制报文
     *          ...
     *      ]
     * }
     *
     *
     */
    aos::FrameEngineReturnType generate_frame_from_user_input(QJsonObject user_input,
                                                              int index,
                                                              aos::ParamValuePack* ppvp,
                                                              QString& error);
    aos::FrameEngineReturnType generate_frame_from_user_input(QByteArray msgkey,
                                                              QList<aos::ParamSugar*> usr_sgrs,
                                                              QList<aos::ParamSugar*> full_sgrs,
                                                              QJsonArray input_ja,
                                                              aos::ParamValuePack* ppvp,
                                                              QString& error);


    /**
     * @brief generate_frames 使用 generate_frame_from_user_input 报文生成序列
     * @param one_user_input
     * @param ppvp
     * @param msgkey, 返回当前解析的msgkey的值
     * @param retype
     * @param error
     * @return 返回生成的报文列表
     */
    QByteArrayList generate_frames_against_msgkey(QJsonObject one_user_input,
                                                  aos::ParamValuePack* ppvp,
                                                  QByteArray& msgkey,
                                                  aos::FrameEngineReturnType& retype,
                                                  QString& error);

    /**
     * @brief generate_frames
     * 最终生成根据msgkey分类的报文序列映射Map，得到此映射后，遍历map后将相应的报文加入到StateSeq中的相应state下的stash中
     * @param user_input_ja
     * @param ppvp
     * @param retype
     * @param error
     * @return Map<<msgkey, int>, frames> 返回报文msgkey-->报文列表的映射
     */
    QMap<QPair<QByteArray, int>, QByteArrayList> generate_frames(QJsonArray user_input_ja,
                                                                 aos::ParamValuePack* ppvp,
                                                                 aos::FrameEngineReturnType& retype,
                                                                 QString& error);


    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */



//    /**
//     * @brief init
//     * 初始化报文引擎工厂
//     * @param factory
//     * @param fdef
//     */
//    void init(aos::FrameEngineFactory* factory, aos::FrameDef* fdef);

    /**
     * @brief trial0
     * 根据指定的msgkey，生成参数值数据包
     * @param msgkey
     * @param ppvp
     */
    void trial0(const QByteArray& msgkey, aos::ParamValuePack* ppvp);

    QVector<int> msgkey_byte_indices() const;
    void set_msgkey_byte_indices(const QVector<int> &msgkey_byte_indices);

    QMap<QByteArray, QVector<aos::ParameterDefEx *> > frame_templates() const;
    void set_frame_templates(const QMap<QByteArray, QVector<aos::ParameterDefEx *> > &frame_templates);
    QVector<aos::ParameterDefEx*> frame_template(const QByteArray& msgkey) const;
    bool has_frame_template(const QByteArray& msgkey);

    QList<aos::ParamSugar*> default_user_sugars(const QByteArray& msgkey) const;

    /**
     * @brief has_variant_size_parameter 返回msgkey下是否有变长度参数
     * @param msgkey
     * @return
     */
    bool has_variant_size_parameter(const QByteArray& msgkey);

    QMap<QByteArray, aos::ByteEnumSet *> enum_sets() const;
    void set_enum_sets(const QMap<QByteArray, aos::ByteEnumSet *> &enum_sets);
    aos::ByteEnumSet* enum_one_or_null(const QByteArray& enum_name);


    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */


    QVector<int> payload_length_indices() const;
    QVector<int> frame_length_indices() const;
    void set_payload_length_indices(const QVector<int> &payload_length_indices);
    void set_frame_length_indices(const QVector<int> &frame_length_indices);

//    void init_parcels(aos::FrameDef* fdef);
    void init_parcels();

    /**
     * @brief is_msgkey 当前引擎中是否包含有这个msgkey，也就是检查frame_templates中是否包含msgkey
     * @param msgkey
     * @return
     */
    bool is_msgkey(QByteArray msgkey);

    QByteArrayList msgkeys() const;

//    QVector<int> msgkey_byte_start_indices(const QByteArray& msgkey);

    QByteArray msgkey_default();

    /**
     * @brief msgkey_notes
     * msgkey note相关
     * @return
     */
    QMap<QByteArray, QString> msgkey_notes() const;
    void set_msgkey_notes(const QMap<QByteArray, QString> &msgkey_notes);
    /**
     * @brief msgkey_note
     * @param msgkeyhex, hex encoded
     * @return
     */
    QString msgkey_note(const QByteArray& msgkeyhex);

    /**
     * @brief keyedmode_note
     * @param keyedmode, keyedmode, in chars
     * @return
     */
    QString msgkeyedmode_note(const QByteArray& keyedmode); // msgkeyedmode == msgkey/submodes

    /**
     * @brief checksums
     * checksums相关
     * @return
     */
    QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings *>> checksums() const;
    void set_checksums(const QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings *>> &checksums);
    QMap<QByteArray, aos::CheckSumSettings *> checksums(QByteArray msgkey_filter) const;

    QList<aos::CheckSumSettings *> checksums_ordered() const;

    void add_checksum_settings(aos::CheckSumSettings* c);

    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */


    /**
     * @brief fillers
     * fillers相关
     * @return
     */
    QMap<QByteArray, aos::Filler *> fillers();
    void set_fillers(const QMap<QByteArray, aos::Filler *> &fillers);
    aos::Filler* filler_or_null(const QByteArray filler_name);

    /**
     * @brief filler_by_target_or_null
     * 根据filler的target查找filler
     * @param filler_name
     * @return
     */
    aos::Filler* filler_by_target_or_null(const QByteArray filler_target_param);

    QMap<QByteArray, QByteArrayList> msgkey_fillers() const;
    void set_msgkey_fillers(const QMap<QByteArray, QByteArrayList> &msgkey_fillers);
    QByteArrayList msgkey_fillers(const QByteArray& msgkey);

    /**
     * @brief is_filler_param_hint
     * 判定参数是否为某个填充器filler的param_hint(参数提示)
     * @param filler_param_hint
     * @return
     */
    bool is_filler_param_hint(const QByteArray& filler_param_hint);

    /**
     * @brief is_filler_target_param
     * 判定参数是否为某个填充器filler的target_param(参数目标)
     * @param filler_target_param
     * @return
     */
    bool is_filler_target_param(const QByteArray& filler_target_param);

    /**
     * @brief param_def_one_or_null
     * param def参数相关
     * @param name
     * @return
     */
    aos::ParameterDef* param_def_one_or_null(const QByteArray& name);

    /**
     * @brief param_defex_one_or_null
     * 在msgkey确定后，提取某个参数定义扩展paramDefEx
     * @param msgkey
     * @param name 参数定义名
     * @return
     */
    aos::ParameterDefEx* param_defex_one_or_null(const QByteArray& msgkey, const QByteArray& name);


    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */



    /**
     * @brief msgkey_parts
     * msgkey part相关
     * @param msgkey
     * @return
     */
    QByteArrayList msgkey_parts(const QByteArray& msgkey);
    QMap<QByteArray, QByteArrayList> msgkey_parts() const;
    void set_msgkey_parts(const QMap<QByteArray, QByteArrayList> &msgkey_parts);

//    QMap<QByteArray, QMap<QByteArray, aos::MsgkeyPartDetails*>> msgkey_parts_map() const;
//    void set_msgkey_parts_map(const QMap<QByteArray, QMap<QByteArray, aos::MsgkeyPartDetails*>> &msgkey_parts_map);

    /**
     * @brief msgkey_byte_start_indices
     * msgkey字节起始索引相关
     * @param msgkey
     * @return
     */
    QVector<int> msgkey_byte_start_indices() const;
    void set_msgkey_byte_start_indices(const QVector<int> &msgkey_byte_start_indices);
    bool is_msgkey_byte_start_index(const int index);

    bool is_frame_length_indices(const int index);

    bool is_payload_length_indices(const int index);

    QVector<int> payload_range_indices() const;
    void set_payload_range_indices(const QVector<int> &payload_range_indices);

    /**
     * @brief is_checksum_param
     * @param msgkey
     * @param param_name
     * @return
     */
    bool is_checksum_param(const QByteArray msgkey, const QByteArray param_name);

    QString keyed_name() const;
    void set_keyed_name(const QString &keyed_name);

    qint64 timestamp_of_lastmodified() const;
    void set_timestamp_of_lastmodified(const qint64 &timestamp_of_lastmodified);

    /**
     * @brief msgkey, 从报文中获取msgkey
     * @param frame
     * @return
     */
    QByteArray msgkey(const QByteArray& frame);


    /**
     * @brief possessing_msgkey 判断一个frame中是否包含有msgkey
     * @param frame
     * @return
     */
    bool possessing_msgkey(const QByteArray& frame);

    /**
     * @brief get_sugared_param_name_index
     * 给定msgkey、参数糖名称和位掩码，获得参数在糖化列表sugars中的索引和掩码索引
     * @param msgkey
     * @param submodes 子模式列表
     * @param sgrd_param_name 参数糖名称 e.g. PARAM_major, or PARAM_major/PARAM_minor
     * @param bitmask 位掩码
     * @return QPair<参数索引, 子参数索引, 位掩码索引，参数糖指针>， 如果不是位枚举，则位掩码等于-1
     */
    std::tuple<int, int, int, aos::ParamSugar*> get_sugared_param_and_bitmask_index(const QByteArray msgkey,
                                                                               QByteArrayList submodes,
                                                                               const QByteArray sgrd_param_name,
                                                                               const QByteArray bitmask);


    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */



    QString canonical_name() const;
    void set_canonical_name(const QString &canonical_name);

    /**
     * @brief build_ppvp_by_default
     * 更新了ppvp中的数据，其中与filler相关的数据，也经过了初始化，变长度参数被正确初始化
     * @param msgkey
     * @param ppvp
     * @param only_build_variant_sized_param 仅加载变化长度类型参数的默认值，如果要全部都加载默认值，则设定为false
     */
    void build_ppvp_by_default(const QByteArray msgkey, aos::ParamValuePack* ppvp, bool only_build_variant_sized_param);


    /**
     * @brief get_pdefs_in_order
     * @param msgkey
     * @param pdefs
     */
    void get_pdefs_in_order(const QByteArray msgkey, QList<aos::ParameterDef*>& pdefs);

    /**
     * @brief checksum_simple_verify 简单校验和计算
     * @param frame 校验报文
     * @param checksum_start_index 在校验报文中，校验和起始索引
     * @param checksum_width 校验和宽度
     * @return 是否校验成功
     */
    bool checksum_simple_verify(const QByteArray& frame, int checksum_start_index, int checksum_width);

    /**
     * @brief 包字段意义映射 关键函数
     * @param frame
     * @return
     */
    //const QVector<QByteArray>& reparse(const QByteArray& frame);
    QVector<QByteArray> reparse(const QByteArray& frame);

    /**
     * @brief reparse 获得报文中某个参数的值，如果根据msgkey并不存在相应的参数，则返回空
     * @param frame
     * @param param
     * @param paramtype
     * @return
     */
    const QByteArray reparse(const QByteArray& frame,
                             const QByteArray& param,
                             aos::ParamDataType& paramtype);

    /**
     * @brief reparse 获得报文中多参数的值，如果根据msgkey并不存在相应的参数，则返回空
     * @param frame
     * @param params
     * @param paramtypes
     * @return
     */
    const QByteArrayList reparse(const QByteArray& frame,
                                 const QByteArrayList& params,
                                 QList<aos::ParamDataType>& paramtypes);

    /**
     * @brief reparse
     * 假设frames中都具备同样的msgkey，进而给定params，针对每个frames中的frame，都做一样的
     * 数据拆解，并放到返回数据列表中，针对params的顺序，将其解析的类型顺次放到paramtypes中
     * @param frames
     * @param params
     * @param paramtype
     * @return
     */
    const QList<QByteArrayList> reparse(const QByteArrayList& frames,
                                        const QByteArrayList& params,
                                        QList<aos::ParamDataType>& paramtypes);

    /**
     * @brief append_json_array，解析二进制报文，映射到Json的工具函数
     * @param ja，结果JsonArray
     * @param cache0
     * @param type
     * @param svtype
     */
    void cache_append_to_json_array(QJsonArray& ja,
                                    QByteArray cache0,
                                    const aos::ParamDataType& type,
                                    const aos::SugarValueType& svtype);

    /**
     * @brief cache_to_json_value，解析二进制报文，映射到Json的工具函数
     * @param cache0，输入二进制报文片段
     * @param type
     * @param svtype
     * @return 输出JsonValue
     */
    QJsonValue cache_to_json_value(QByteArray cache0,
                                   const aos::ParamDataType& type,
                                   const aos::SugarValueType& svtype);

    QString note() const;
    void set_note(const QString &note);

    /**
     * @brief simple_frame_head 适用于**简单**的报文头的提取，复杂的报文引擎定义不适用
     * @return
     */
    QByteArray simple_frame_head();

    /**
     * @brief simple_frame_payload 适用于**简单**的payload的提取，复杂的报文引擎定义不适用
     * @return
     */
    QByteArray simple_frame_payload(const QByteArray& frame);

    /**
     * @brief simple_frame_payload 适用于**简单**的结构参数的提取，复杂的报文引擎定义不适用
     * @return
     */
    bool simple_framing_parameters(QByteArray &head,
                                   int &frame_length_fixed,
                                   int &frame_length_bytes_start_index,
                                   int &frame_length_bytes_width);

    /**
     * @brief simple_payload_update
     * 适用于**简单**的payload数据刷新，仅接受:
     * 1. 少于等于一个checksum
     * 2. 校验与msgkey无关的
     * 3. 校验位在报文最后
     * @param trial0_frame, 一般是经过trial0操作得到的frame
     * @param payload
     * @param error, 返回false后，error会提示错误
     * @return 成功刷新返回true，失败返回false
     */
    bool simple_payload_update(QByteArray& trial0_frame, const QByteArray& payload, QString& error);

    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */

    int frame_length_fixed() const;

    void set_frame_length_fixed(int frame_length_fixed);

    QList<aos::ParamSugar*> get_active_user_sugar_list(const QByteArray msgkey);

    /**
     * @brief get_active_user_sugar_tree
     * some user sugar possesses subsugars as the cycled parameter sugars for example.
     * @param msgkey
     * @return
     */
    QList<aos::ParamSugar*> get_active_user_sugar_tree(const QByteArray msgkey);

    /**
     * @brief load_engine
     * @param parent
     * @param canonical_path
     * @return
     */
    static aos::FrameEngineCore* load_engine(QObject* parent, const QString& canonical_path);

    static void load_engines();
private:

    const QVector<QByteArray>& const_parcel(QByteArray msgkey) const;
    QVector<QByteArray>& parcel(QByteArray msgkey);
    void _refresh_parcel(const QByteArray &msgkey, const QByteArray& frame);

    /**
     * @brief reparse_frame_to_json_array
     * 将frame转化为json array的params ja参数
     * @param frame
     * @param paramsja
     */
    void _reparse_frame_to_json_array(const QByteArray& frame, QJsonArray& ja);
    void _reparse_frame_to_json_array_core(QByteArray msgkey, const QByteArray& frame, QJsonArray& ja, bool user_only);

    QVector<aos::ParameterDefEx*> get_frame_template(const QByteArray& msgkey) const;

protected:

    /**
     * @brief get_active_user_sugars
     * @param msgkey
     * @param submodes
     * @param deep_search, set true will carry out deep search by parameter fillers under this msgkey
     * @return
     */
    QList<aos::ParamSugar*> get_active_user_sugar_list(const QByteArray msgkey, QByteArrayList submodes);
    QList<aos::ParamSugar*> get_sugars_sorted(const QMap<QByteArray, aos::ParamSugar*>& sugars);
    QList<aos::ParamSugar*> get_sugars_sorted(QList<aos::ParamSugar*> sugars);


    /*
     *
     * ！！！
     *
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     * 注意不要向FrameEngineCore中添加任何信号和槽函数
     *
     * FrameEngineCore是可能频繁加载切换的数据模块，
     * 如果有了信号槽，信号槽运行中，但FrameEngineCore有可能会被释放导致不可预知的错误
     * deleteLater虽然可以延迟此类释放过程，但此种处理方式不够优雅：FrameEngineCore按照最
     * 初的设计，只存储静态的报文解析数据，尽量少存储各类逻辑
     *
     * NO SIGNALS AND SLOTS ALLOWED IN FrameEngineCore
     */

protected:

    QVector<int> msgkey_byte_indices_;
    QVector<int> msgkey_byte_start_indices_;

    QVector<int> payload_length_indices_;
    QVector<int> payload_range_indices_;

    int frame_length_fixed_;
    QVector<int> frame_length_indices_;

    /**
     * @brief frame_templates_
     * msgkey --> param def extensions (ParamDefEx)
     * msgkey向参数列表的映射
     */
    QMap<QByteArray, QVector<aos::ParameterDefEx*>> frame_templates_;

    /**
     * @brief filler_params_
     * msgkey --> 变长参数填充器表示名称的列表，一个msgkey可能映射对应多个填充器
     */
    QMap<QByteArray, QByteArrayList> msgkey_fillers_;

    // msgkey --> explaination of msgkey notes
    QMap<QByteArray, QString> msgkey_notes_;

    // msgkey      msgkey part (in order)
    QMap<QByteArray, QByteArrayList> msgkey_parts_;

    // msgkey        sugar list (the order in list is important)
    QMap<QByteArray, QList<aos::ParamSugar*>> default_user_sugar_cache_map_;
    QMap<QByteArray, QList<aos::ParamSugar*>> default_full_sugar_cache_map_;
    QMap<QByteArray, QJsonObject> interface_jo_cache_map_;

//    // 加速通过msgkey和param_name访问到对应的参数扩展定义ParameterDefEx
//    // msgkey          param name        param def ex
//    QMap<QByteArray, QMap<QByteArray, aos::ParameterDefEx>> templated_param_def_cache_map_;

//    // msgkey        sugarpile-keyedvalue   sugarpile(submodes)
//    QMap<QByteArray, QMap<QByteArray,       QByteArrayList>> keyedvalued_sugarpile_map_;

    QMap<QByteArray, aos::ParameterDef*> param_defs_;
    QMap<QByteArray, aos::ByteEnumSet*> enum_sets_;

    // msgkey --> <param name --> check sum settings>
    QMap<QByteArray, QMap<QByteArray, aos::CheckSumSettings *>> checksums_;

    /**
     * @brief fillers_
     * 所有填充器列表
     */
    QMutex m_fillersMutex;
    QMap<QByteArray, aos::Filler*> fillers_;

    // not for persistence
    QMap<QByteArray, aos::ParameterParcel*> parcels_;

    QString note_;
    QString keyed_name_;  // e.g.: FRAME_jingyao_1yht
    QString canonical_name_; // e.g.: /org/jingyao/FRAME_jingyao_1yht

    /**
     * @brief timestamp_of_lastmodified_
     * 上次更新时间戳
     */
    qint64 timestamp_of_lastmodified_;

    /**
     * @brief tmp_ppvp_
     * 临时ppvp数据
     */
    aos::ParamValuePack* tmp_ppvp_;

};

//class AOS_KERNEL_CORE_EXPORT MsgkeyPartDetails : public QObject {
//    Q_OBJECT
//public:
//    explicit MsgkeyPartDetails(QObject *parent = nullptr);

//    void from_json(QJsonObject jo);
//    void to_json(QJsonObject& jo);

//    QMap<QByteArray, aos::SugarPile *> sugarpiles() const;
//    void set_sugarpiles(const QMap<QByteArray, aos::SugarPile *> &sugarpiles);

//    QByteArrayList submodes();
//    aos::SugarPile* submode_or_null(QByteArray submode_or_null);
//    bool has_submode(QByteArray submode);

//    /**
//     * @brief any_submodes 检查是否submodes为空
//     * @return
//     */
//    bool any_submodes() const;

//    QByteArray mk_part() const;
//    void set_mk_part(const QByteArray &mk_part);

//    QByteArray hot_param_name() const;
//    void set_hot_param_name(const QByteArray &hot_param_name);

//    /**
//     * @brief sugarpile_triggered 通过触发值搜索命中的sugarpile(submode)
//     * @param hot_param_value_extra 触发值, 通常是以hex的bytearray形式存在
//     * @return
//     */
//    aos::SugarPile* sugarpile_triggered(const QByteArray& hot_param_value_extra);

//private:

//    // in sugars_ of sugarpile, there is a hot param could be triggered by value extra
//    // hot_param_name_ only being set by PayloadDef, could not be set in other scenarios
//    // 热参数名，是糖堆中的某个参数糖的名字，这个参数糖一般是ConstType，并携带一个ValueExtra
//    // 热参数专门用于在糖堆中选出一个糖堆来糖化报文，引导用户的输入，解析报文的输出
//    QByteArray hot_param_name_;
//    int hot_param_index_;

//    // msgkey part
//    QByteArray mk_part_;

//    // sugar pile name --> sugar pile
//    QMap<QByteArray, aos::SugarPile*> sugarpiles_;
//};

}


#endif // FRAMEENGINECORE_H
