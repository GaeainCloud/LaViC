#ifndef INSTFIELDMEDIA_H
#define INSTFIELDMEDIA_H

#include "instagent_export_globals.h"
#include <QObject>
#include <QHash>
#include <QQueue>

#include "InstSensingMediaTmpl.h"
#include "InstFieldMediaGlobals.h"

namespace iagnt {
class Instagent;
}
namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};
namespace ifldmd {

class InstSensingMedia;
class InstSensingMediaTmpl;
class InstSensingMediaSettingsBase;

class INSTAGENT_EXPORT InstFieldMedia : public QObject
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    explicit InstFieldMedia(iagnt::Instagent* instagent, QObject *parent);

    virtual ~InstFieldMedia();

    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    void position(double& lon, double& lat, double&hgt, int& ref);

    /**
     * @brief emit_passive_smd
     * loop on all sensing media and emit passive sensing medias
     */
    void emit_passive_smd(const double &lon,
                          const double &lat,
                          const double &hgt,
                          const int &ref);

    bool passive() const;
    void set_passive(bool new_passive);

    int multiplier() const;
    void set_multiplier(int newMultiplier);

    iagnt::Instagent *instagent() const;

    iagnt::Instagent *agent() const;

    FieldMediaIndexType field_media_id() const;

    // USED WHEN INSERTING field media to Instagent ONLY
    void set_field_media_id(int newField_media_id);

    SensingMediaIdTypes sensing_media_modsigs_ordered() const;

    /**
     * @brief create_sensingmedia
     * 找到感知域中，符合工作模式的第index个感知域，并进行复制拷贝构造
     * @param wkmd, 要搜索的一个工作模式
     * @param wkmdex, 一般留空，要搜索的一个工作模式扩展字段，如果为空，使用满足wkmd匹配的第一个smdtmpl作为生成smd的模板
     * @param index, 默认找到第index个感知域，默认是0（找第一个），为了算法加速提供的index搜索起始索引
     * @param ok, 有可能申请感知域的时候，总数量超过了最大限制multiplier，此时会申请失败
     * @return 感知域的modsig
     */
    SensingMediaIdType create_sensingmedia(const InstFieldMediaSensingMediaWorkingMode& wkmd,
                                           const QString& wkmdex,
                                           SensingMediaIdType modsig_assigned,
                                           int index,
                                           bool& ok);

    /**
     * @brief recycle_sensingmedias
     * 一些超时未再刷新的感知域将会被假删除（回收），这些被回收的感知域会被标定为recycled为true，可以被再次分配使用。
     */
    void recycle_sensingmedias();

    /**
     * @brief sensingmedia_or_null
     * 给定调制指纹，返回感知域，如果不存在就返回空指针
     * @param modsig
     * @return 感知域或空指纹
     */
    InstSensingMedia* sensingmedia_or_null(const SensingMediaIdType& modsig, const QString& smdtmplkey);

    InstSensingMediaTmpl* sensingmediaTmpl_or_null(const QString& smdtmplkey);

    InstSensingMedia* sensingmedia_or_null_by_workingmode(const QString& smdtmplkey, InstFieldMediaSensingMediaWorkingMode workingmode);

//    std::vector<std::tuple<FieldMediaIndexType, SensingMediaIdType,WAVE_PTY_USAGE_TYPE>> getSensingMediaIds();

    QString keyword() const;
    void setKeyword(const QString &newKeyword);

    QString key() const;
    void setKey(const QString &newKey);

    void getOffsets(double& offsetx,
                    double& offsety,
                    double& offsetz);

public:
    void set_smds_modify_sig_func_callback(smds_modify_sig_func_callback _smds_modify_sig_func_callback);
    void deal_smds_modify_sig_func_callback();
    smds_modify_sig_func_callback m_smds_modify_sig_func_callback;


    void deal_sense_update_immediately_func_callback(const SensingMediaIdType &newModulation_sig);
    void set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback);
    sense_update_immediately_func_callback m_sense_update_immediately_func_callback;



    InstFieldMediaOrient orient() const;

    QString sensorFusionUnitPlugin() const;

    QString sensorFusionUnitPluginSettings() const;

private:

    FieldMediaIndexType field_media_id_;

    /**
     * @brief keyword_
     * 关键字
     */
    QString keyword_;

    QString key_;

    iagnt::Instagent* instagent_ = nullptr;

    /**
     * @brief ref_x_
     * 参考偏移量x，如果感知域附着在一个实体上，那么感知域参考x轴的偏移量
     */
    double ref_x_;

    /**
     * @brief ref_y_
     * 参考偏移量y，如果感知域附着在一个实体上，那么感知域参考y轴的偏移量
     */
    double ref_y_;

    /**
     * @brief ref_z_
     * 参考偏移量z，如果感知域附着在一个实体上，那么感知域参考z轴的偏移量
     */
    double ref_z_;


    InstFieldMediaOrient orient_ = FMD_ORIENT_HORIZON;


    QStringList sensing_media_templates_ordered_;

    /**
     * @brief smds_map_
     * 一个场域可以有多个感知域，例如预警机可能有一个主扫描感知域，但是其相控阵雷达可以跟踪多大600个目标
     * 内部使用indexes进行索引，实例化时，外部使用source_id进行索引
     * smd template key -> SensingMediaTmpl
     * smd_123456789
     */
    QHash<QString, InstSensingMediaTmpl*> smd_tmpls_map_;


    /**
     * @brief passive_
     * 设置当前场是否为被动感知域
     */
    bool passive_ = false;


    std::atomic<bool> m_bValid;

    QString m_sensorFusionUnitPlugin;
    QString m_sensorFusionUnitPluginSettings;
};


}



#endif // INSTFIELDMEDIA_H
