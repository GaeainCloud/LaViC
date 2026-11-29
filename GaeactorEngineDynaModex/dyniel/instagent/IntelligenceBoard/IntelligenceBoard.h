#ifndef INTELLIGENCEBOARD_H
#define INTELLIGENCEBOARD_H

#include <QObject>
#include "Instagent.h"

namespace iagnt {

class IntelligenceItem;
class IntelligenceData;
class IntelligenceBoard : public QObject
{
    Q_OBJECT
public:

    explicit IntelligenceBoard(Instagent* instagent, QObject *parent);
    virtual ~IntelligenceBoard();

    void clear_resource();
    Instagent *instagent() const;

    /**
     * @brief is_target_known_by_space_index
     * 判断是否为已知目标
     * @param dfagntid(空间索引)
     * @return
     */
    bool is_target_known_by_dfagntid(const DataFusionedAgentIdType& df_agnt_id);

    /**
     * @brief set_target_space_index_and_modsig
     * 存储数据融合数据目标实体ID, 和所占用的感知域的指纹
     * @param dfagntid
     * @param modsig
     */
    void set_target_dfagntid_and_modsig(const DataFusionedAgentIdType& df_agnt_id, const ifldmd::SensingMediaIdType& modsig);

    /**
     * @brief get_smd_bind_by_target
     * @param dfagntid
     * @return
     */
    IntelligenceItem* get_iitem_by_dfagntid_or_nullptr(const DataFusionedAgentIdType& df_agnt_id);

    /**
     * @brief get_smds_bind_by_target_or_nullptr
     * @param dfagntid
     * @return
     */
    ifldmd::SensingMediaIdTypes get_modsigs_by_dfagntid(const DataFusionedAgentIdType& df_agnt_id);

    /**
     * @brief recycle_smd_modsig
     * @param modsig
     */
    void recycle_smd_modsig(const ifldmd::SensingMediaIdType& modsig);

    /**
     * @brief recycle_iitems_if_outdated
     * 向界面提供清理长时间失效未被刷新的实体
     * @param outdate_interval_ms, 判断清理的超时时间 ms
     */
    void recycle_iitems_if_outdated(qint64 outdate_interval_ms);

    /**
     * @brief iitems
     * @return 所有的在当前实体情报板中的实体空间索引
     */
    DataFusionedAgentIdTypes iitems();


    InstagentIntelligentBoardTypes ibtype() const;
    void set_ibtype(InstagentIntelligentBoardTypes newIbtype);

    /**
     * @brief bind_intelligence_item_and_data
     * 绑定情报对象和情报数据
     * @param iitem
     * @param idata
     */
    void bind_intelligence_item_and_data(IntelligenceItem* iitem, IntelligenceData* idata);

    /**
     * @brief bind_intelligence_item_and_data
     * 接触绑定情报对象和情报数据，情报对象和情报数据要相互绑定的情况下，才能解除绑定
     * @param iitem
     * @param idata
     */
    void unbind_intelligence_item_and_data(IntelligenceItem* iitem, IntelligenceData* idata);

    void add_intelligence_data(IntelligenceData* idata);

    void remove_intelligence_data(const QString& iSig);

private:

    /**
     * @brief instagent_
     * 父级实体的指纹
     */
    Instagent* instagent_ = nullptr;

    /**
     * @brief ibtype_
     * 情报板的类型，往往包含几种：
     * 可见光类型和电磁波类型，类型的不同会影响操作页面和操作模式的不同
     * 可见光类型下，情报板以视口视景为主要信息来源
     * 电磁波类型下，
     */
    InstagentIntelligentBoardTypes ibtype_;

    /**
     *
     * @brief modsig_datafusioned_agent_mappings_
     * 数据融合后辨认出来的实体指纹做的映射 -> 情报单元
     * 同一个实体下可能绑定了多个感知域，这多个感知域可能会同时识别到同一个实体
     *
     * 例如宙斯盾舰，多台雷达如果同时照射了同一个目标，那么可能同一个实体会有多个感知域（IntelligenceItem中包含多个感知域）
     * 例如拦截弹本身，也会包含情报板数据，情报板数据可能维护多种来源的目标数据：
     * 1. COMM 来自于宙斯盾的目标压入情报板
     * 2. COMM 来自于预警机的目标压入情报板
     * 3. COMM 来自于卫星的目标压入情报板
     * 4. DETC 来自于拦截弹自身的红外传感器刷新情报板
     * 5. DETC 来自于拦截弹自身的雷达传感器刷新情报板
     * 实体可以访问多种来源目标数据，然后通过数据融合算法，构造出专门用于navigate的最终执行目标数据
     *
     * 注意情报数据IntelligenceData可能会跟情报对象IntelligenceItem绑定，也就是二者可以可选互相绑定
     *
     * DataFusioned Agent ID -> intelligence item
     *
     */
    QHash<DataFusionedAgentIdType, IntelligenceItem*> datafusionedagent_modsigs_mappings_;


    /**
     * @brief intelligence_data_
     * 情报数据，可能并没有一个反馈的AgentId去替代，可能仅仅是描述一个位置，绑定一个情报和指令数据，并下达数据
     * 包含的数据有：
     *  情报指纹
     *  位置摘要
     *  几何精细结构
     *  进近方向
     *  离开方向
     *  进近方向说明
     *  离开方向说明
     *  Unix时间，精确到秒，单位秒
     *  情报发布来源
     *  情报标记码
     *  情报数据包
     *  用途，务必是一个这个数据要用作他用的明确动词
     *  补丁字段
     *  多媒体对象
     *  多媒体对象类型
     *  多媒体对象类型拓展
     *  多媒体对象OSS存储服务Url
     *  多媒体对象OSS存储指纹
     *  多媒体对象OSS存储桶名称
     *  多媒体对象说明
     *  多媒体对象本地路径
     *
     *
     *  注意情报数据IntelligenceData可能会跟情报对象IntelligenceItem绑定，也就是二者可以可选互相绑定
     *
     *  情报指纹 -> 情报指纹
     */
    QHash<QString, IntelligenceData*> intelligence_data_;

};

}


#endif // INTELLIGENCEBOARD_H
