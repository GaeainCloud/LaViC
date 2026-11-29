#ifndef INTELLIGENCEITEM_H
#define INTELLIGENCEITEM_H

#include <QObject>
#include "Instagent.h"
#include "InstFieldMedia.h"

namespace iagnt {

class IntelligenceData;
class IntelligenceItem : public QObject
{
    Q_OBJECT
public:
    explicit IntelligenceItem(QObject *parent = nullptr);
    
    DataFusionedAgentIdType& tgt_agent_id_ref();

    QList<ifldmd::SensingMediaIdType>& modsigs_ref();

    void update_timestamp();

    quint64 timestamp() const;

    IntelligenceData *bind_idata() const;
    void set_binding_idata(IntelligenceData *new_binding_idata);
    void reset_binding();

private:
    
    // 就是存储目标的Agent实例的Id，但是逻辑上对于严肃的对抗而言，是不能直接使用这个逻辑的
    DataFusionedAgentIdType tgt_agent_id_;

    // 同一个目标可能是被多个感知域（不同的调制指纹）发现识别到，但是都融合归于同一个目标
    QList<ifldmd::SensingMediaIdType> modsigs_;

    // 上次刷新情报数据的时间戳
    quint64 timestamp_;

    /**
     * @brief binding_idata_
     * 绑定情报数据
     */
    IntelligenceData* binding_idata_;



};

}



#endif // INTELLIGENCEITEM_H
