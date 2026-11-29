#ifndef INTERFACEITEM_H
#define INTERFACEITEM_H

#include "AosKernelCommon.h"
#include <QObject>
#include "aosk_core_export_global.h"

namespace aos {

class ParameterDef;
class ParameterDefEx;
/**
 *
 * @brief The InterfaceItem class
 * 接口项InterfaceItem往往以列表形式存在，理解接口项首先要理解接口列表
 * 接口列表一定是线性的，但是Frama引擎所解析的各种协议参数往往是呈现层级结构的，例如：
 * 这是一个典型的Frama引擎中描述的接口，其中参数可能是存在层级的，如果能将层级关系拉
 * 平成列表方式存储，会在很多情况下方便数据处理，接口项就是这个树形接口层级关系拉平成
 * 线性列表后列表中的某一项
 * [
 *     {
 *         "msgkey": "a205",
 *         "params": [
 *             [                                                次序
 *                 3, // --深度depth_==0    ------------------    0  一个接口项  --+
 *                 [                                                             |
 *                     // --深度depth_==1   ------------------    1  一个接口项  --+
 *                     [                                                         |
 *                         103675, // --深度depth_==2   ------    2  一个接口项  --+
 *                         30998,          ------------------    3  -------------+
 *                         40090,          ------------------    4  -------------+
 *                         1577542287      ------------------    5  -------------+
 *                     ],
 *                     [
 *                         103675,         ------------------    6  -------------+
 *                         30998,          ------------------    7  -------------+--- 将树形接口，拉平成线性列表
 *                         40090,          ------------------    8  -------------+
 *                         1577542287      ------------------    9  -------------+
 *                     ],
 *                     [
 *                         103675,         ------------------    10 -------------+
 *                         30998,          ------------------    11 -------------+
 *                         40090,          ------------------    12 -------------+
 *                         1577542287      ------------------    13 -------------+
 *                     ]
 *                 ]
 *             ]
 *         ],
 *         "submodes": [
 *         ]
 *     }
 * ]
 *
 *
 */
class AOS_KERNEL_CORE_EXPORT InterfaceItem : public QObject
{
    Q_OBJECT
public:
    explicit InterfaceItem(QObject *parent = nullptr);
    void to_json(QJsonObject& jo);

    void init(int depth,
              int index,
              aos::ParameterDefEx* pdefx);
    void init(int depth,
              int index,
              int src_byte_start_index,
              int src_param_width,
              aos::ParameterDef* pdef);

    int depth() const;
    void set_depth(int depth);

    QByteArray src_param_name() const;
    void set_src_param_name(const QByteArray &src_param_name);

    int index() const;
    void set_index(int index);

    QString tgt_param_name() const;
    void set_tgt_param_name(const QString &tgt_param_name);

    QPair<QByteArray, QByteArrayList> msgkey_submodes() const;
    void set_msgkey_submodes(const QPair<QByteArray, QByteArrayList> &msgkey_submodes);

    int src_start_index() const;
    void set_src_start_index(int src_start_index);

    int src_param_width() const;
    void set_src_param_width(int src_param_width);

    QString src_note() const;
    void set_src_note(const QString &src_note);

    aos::ParamMappingDataType tgt_param_type() const;
    void set_tgt_param_type(const aos::ParamMappingDataType &tgt_param_type);

    QString src_tgt_conv() const;
    void set_src_tgt_conv(const QString &src_tgt_conv);

private:

    /**
     * 举例说明深度的意义
     * [
     *     {
     *         "msgkey": "a205",
     *         "params": [
     *             [                                                次序
     *                 3, // --深度depth_==0    ------------------    0  一个接口项  --+
     *                 [                                                             |
     *                     // --深度depth_==1   ------------------    1  一个接口项  --+
     *                     [                                                         |
     *                         103675, // --深度depth_==2   ------    2  一个接口项  --+
     *                         30998,          ------------------    3  -------------+
     *                         40090,          ------------------    4  -------------+
     *                         1577542287      ------------------    5  -------------+
     *                     ],
     *                     [
     *                         103675,         ------------------    6  -------------+
     *                         30998,          ------------------    7  -------------+--- 将树形接口，拉平成线性列表
     *                         40090,          ------------------    8  -------------+
     *                         1577542287      ------------------    9  -------------+
     *                     ],
     *                     [
     *                         103675,         ------------------    10 -------------+
     *                         30998,          ------------------    11 -------------+
     *                         40090,          ------------------    12 -------------+
     *                         1577542287      ------------------    13 -------------+
     *                     ]
     *                 ]
     *             ]
     *         ],
     *         "submodes": [
     *         ]
     *     }
     * ]
     *
     *
     */
    int depth_; // 深度
    QByteArray src_param_name_; // 接口来源参数名称
    QString src_note_;       // 接口来源参数备注
    int src_start_index_;    // 接口来源参数报文起始字节序号
    int src_param_width_;    // 接口来源参数报文起始字节宽度

    QString tgt_param_name_; // 接口目标参数名称
    aos::ParamMappingDataType tgt_param_type_; // 接口目标参数类型
    QString src_tgt_conv_;      // src->tgt转换器表达式

    int index_; // 参数序号

};

}


#endif // INTERFACEITEM_H
