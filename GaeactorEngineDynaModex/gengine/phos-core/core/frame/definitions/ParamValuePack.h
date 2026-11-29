#ifndef PARAMVALUEPACK_H
#define PARAMVALUEPACK_H

#include "AosKernelCommon.h"
#include "aosk_core_export_global.h"

namespace aos {

//class FrameDefSegmentBase;
//class FrameDef;
class FrameEngineCore;
class CheckSumSettings;
class Filler;

class AOS_KERNEL_CORE_EXPORT ParamValuePack : QObject {
    Q_OBJECT
public:

    explicit ParamValuePack(QObject* parent);

    void merge(QByteArray key, QByteArray value, aos::Endianness e, bool overwrite);
//    void merge(aos::FrameDefSegmentBase* segment, bool overwirte);

    void remove(QByteArrayList param_to_removes);

    /**
     * @brief update
     * update bytearray data of `param_name` with `value`
     * @param param_name
     * @param value
     */
    void update(QByteArray param_name, QByteArray value);

    /**
     * @brief update
     * update bytearray data of `param_name`, from `index` with `value`
     * @param param_name
     * @param index
     * @param value
     */
    void update(QByteArray param_name, int index, QByteArray value);

    /**
     * @brief update_batch
     * @param values, originally string data to update frame values
     * NOTE that the strings are required to converted to its right value type
     * e.g.
     * $BDWAA,0,,2001813,035445.50,4005.768333,N,11621.500000,E,-9999.9,M
     *
     */
    void update_batch(QStringList values, QByteArray msgkey, aos::FrameEngineCore* engine);

    /**
     * @brief append_param_name_variant_sized
     * @param param_name_variant_sized
     */
    void append_param_name_variant_sized(QByteArray param_name_variant_sized);

    ParameterValueMap value_map() const;

    /**
     * @brief post_process
     * 在报文的存在性约束全部生效后，报文中参数的顺序是混乱的，报文的校验参数尚未更新，同时还有其他一些后处理操作，一并在此处理
     * @param fdef
     */
//    void post_process(aos::FrameDef* fdef);
    void post_process(const QByteArray& msgkey, aos::FrameEngineCore* fengine);

    /**
     * @brief post_process
     * @param framehexba
     * @param fengine
     * @param updates <param_name, param_value>
     * return true if process is good, else false
     * 此函数只更新报文中的某些值，更新前后的报文保持长度严格一致，只更改了其中的校验字节（如果有）
     * 注意：
     * 1. 此函数可以不用过trial0初始化后而直接使用
     * 2. 其中有些变量并未被初始化
     * 3. 此函数只用于更改报文中的值后的重校验封包
     */
    static bool post_process(const QByteArray& framehexba,
                             aos::FrameEngineCore* fengine,
                             const QMap<QByteArray, QByteArray>& updates,
                             QByteArray& framehexba_result);

    /**
     * @brief build_checksum_map
     * 从ppvp中提取checksum对应的参数值
     * @param css, 从engine和fdef都可以得到这个参数
     * @return
     */
    QMap<QByteArray, QByteArray> build_checksum_map(QMap<QByteArray, aos::CheckSumSettings*> css);

    /**
     * @brief get_filler_map
     * 从ppvp中个提取filler对应的参数值
     * @param fillers，从engine和fdef都可以得到这个参数
     * @return
     */
    QMap<QByteArray, QByteArray> build_filler_map(QMap<QByteArray, aos::Filler*> fillers);

    QByteArray param_name_by_byte_start_index(int start_byte_index);
    int byte_start_index_by_param_name(QByteArray param_name);
    void dump_start_index_param_map();

    int param_index_by_param_name(QByteArray param_name);

    QVector<QByteArray> param_names();

    QByteArray param_name(int index);
    QByteArray param_value(QByteArray param_name, bool apply_endianness);

    QByteArray build_msgkey(QVector<int> stable_start_byte_indices);

    void insert_start_byte_index(int index, QByteArray param_name);
    void build_frame_w_endianness();

    /**
     * @brief tmp_frame_w_endianness
     * @return
     *
     *
     */
    QByteArray tmp_frame_w_endianness() const;


    /**
     * @brief get_length_bytes
     * @param length_indices 可以使frame_length_indices或payload_length_indices
     * @return
     *
     *
     */
    QByteArray get_length_bytes(QVector<int> length_indices);

    void clear();

    QMutex& getMutex();

private:

    /**
     * @brief param_value
     * 此函数私有化，是因为访问数据要使用另外一个相仿接口param_value
     * @param param_name
     * @return
     */
    QByteArray param_value(QByteArray param_name);

    void merge(ParameterValueMap vm, QVector<QByteArray> param_names, aos::Endianness e, bool overwrite);

//    // pvp using fdef
//    void sort(aos::FrameDef* fdef);
//    void checksum_bytes_w_endianness(aos::FrameDef* fdef);
//    void update_length_bytes_w_endianness(aos::FrameDef* fdef);

//    QVector<int> msgkey_indices(aos::FrameDef *fdef, bool& ok);

    // pvp using engine
    void checksum_bytes_w_endianness(const QByteArray& msgkey, aos::FrameEngineCore* fengine);
    void update_length_bytes_w_endianness(aos::FrameEngineCore* fengine);

    void _checksum_bytes_core(const QByteArray& msgkey,
                              QList<aos::CheckSumSettings *> checksums);

//    void update_start_byte_indices(aos::FrameDef* fdef);
    void update_start_byte_indices(const QByteArray& msgkey, aos::FrameEngineCore* fengine);

    void update_payload_length_bytes(QVector<int> payload_length_indices, QVector<int> payload_length_range);
    void update_frame_length_bytes(QVector<int> frame_length_indices);



    /**
     * @brief update_msgkeyed_param_values,
     * 本身msgkey携带了设定参数信息，需要拆解msgkey中的参数值，并更新到param_values中
     * @param msgkey
     * @param fengine
     * @param msgkeyed_param_values
     */
    void update_msgkeyed_param_values(const QByteArray& msgkey, aos::FrameEngineCore* fengine);

private:

    void _update_length_bytes(QVector<int> length_indices, QVector<int> length_range);

private:

    /**
     * @brief value_map_
     * value map
     */
    ParameterValueMap value_map_;


    QMap<QByteArray, aos::Endianness> param_endianness_;

    /**
     * @brief param_names_
     * keep parameters order
     */
    QVector<QByteArray> param_names_;

    /**
     * @brief param_names_variant_sized_
     * host the variant sized param names
     */
    QByteArrayList param_names_variant_sized_;

    /**
     * @brief param_start_byte_indices_
     * start byte index -> param name
     */
    QMap<int, QByteArray> param_start_byte_indices_;

    /**
     * @brief tmp_frame_, temporary frame data
     * 注意，在tmp_frame_w_endianness_将会考虑endianness
     */
    QByteArray tmp_frame_w_endianness_;

    /**
     * @brief checksum_params_
     * 用于写入校验数据的参数列表，会根据校验插件执行优先级顺次写入
     */
    QVector<QByteArray> checksum_params_;


    QMutex m_mutex;
};

}



#endif // PARAMVALUEPACK_H
