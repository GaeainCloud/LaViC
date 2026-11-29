#ifndef INSTSENSINGMEDIATMPL_H
#define INSTSENSINGMEDIATMPL_H

#include <QObject>
#include "InstFieldMediaGlobals.h"
#include "InstSensingMedia.h"
#include "instagent_export_globals.h"

namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};

typedef std::function<void ()> smds_modify_sig_func_callback;
namespace ifldmd {

class InstFieldMedia;
class InstSensingMediaSettingsBase;
class INSTAGENT_EXPORT InstSensingMediaTmpl : public QObject
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:

    explicit InstSensingMediaTmpl(InstFieldMedia* fldmd, QObject *parent);

    ~InstSensingMediaTmpl();
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);

    InstFieldMedia *fieldmedia() const;

    InstSensingMediaSettingsBase *settings() const;

    InstFieldMediaSensingMediaWorkingMode init_working_mode() const;
    void setInit_working_mode(InstFieldMediaSensingMediaWorkingMode newInit_working_mode);

    QString smdtmpl_key() const;

    QList<SensingMediaIdType> sensing_media_modsigs_ordered() const;

    /**
     * @brief add_sensingmedia_modsigs_ordered
     * Use this API to update the sensingmedia locations in Instagent
     * @param ismd
     */
    void add_sensingmedia_modsigs_ordered(SensingMediaIdType ismd,
                                          WAVE_PTY_USAGE_TYPE usage_type);

    /**
     * @brief remove_sensingmedia_modsigs_ordered
     * Use this API to update the sensingmedia locations in Instagent
     * @param ismd
     */
    void remove_sensingmedia_modsigs_ordered(SensingMediaIdType ismd);

    /**
     * @brief swap_sensingmedia_modsigs_ordered
     * use the new ismd to replace the ismd old
     * @param ismdold
     * @param ismdnew
     */
    void swap_sensingmedia_modsigs_ordered(SensingMediaIdType ismdold,
                                           SensingMediaIdType ismdnew,
                                           WAVE_PTY_USAGE_TYPE new_usage_type);

    /**
     * @brief remove_all_sensingmedia_modsigs_ordered
     * remove all the sensingmedia modsigs ordered
     */
    void remove_all_sensingmedia_modsigs_ordered();

    QHash<SensingMediaIdType, InstSensingMedia*> sensing_medias();

    InstSensingMedia* sensing_media_or_null(const SensingMediaIdType& modsig);

    InstSensingMedia *sensing_media_or_null_by_workingmode(InstFieldMediaSensingMediaWorkingMode workingmode);

    bool add_sensing_media(InstSensingMedia* smd);

    void remove_sensing_media(const SensingMediaIdType& modsig);

    void remove_all_sensing_medias();

public:

    /**
     * @brief create_sensingmedia
     * 找到感知域中，符合工作模式的第index个感知域，并进行复制拷贝构造
     * @param wkmd, 要搜索的一个工作模式
     * @param wkmdex, 一般留空，要搜索的一个工作模式扩展字段，如果为空，使用满足wkmd匹配的第一个smdtmpl作为生成smd的模板
     * @param index, 默认找到第index个感知域，默认是0（找第一个），为了算法加速提供的index搜索起始索引
     * @param ok, 有可能申请感知域的时候，总数量超过了最大限制multiplier，此时会申请失败
     * @return 感知域的modsig
     */
    SensingMediaIdType create_sensingmedia(SensingMediaIdType modsig_assigned,
                                           int index,
                                           bool& ok);
    /**
     * @brief create_sensingmedia_auto
     * @param ok, 有可能申请感知域的时候，总数量超过了最大限制multiplier，此时会申请失败
     * @return
     */
    SensingMediaIdType create_sensingmedia_auto(bool& ok);

    /**
     * @brief recycle_sensingmedias
     * 一些超时未再刷新的感知域将会被假删除（回收），这些被回收的感知域会被标定为recycled为true，可以被再次分配使用。
     */
    void recycle_sensingmedias();

    QString smdtmpl_keyword() const;

    int multiplier() const;

    QJsonObject tmpl_obj() const;

public:
    void deal_smds_modify_sig_func_callback();
    void set_smds_modify_sig_func_callback(smds_modify_sig_func_callback _smds_modify_sig_func_callback);
    smds_modify_sig_func_callback m_smds_modify_sig_func_callback;


    void deal_sense_update_immediately_func_callback(const SensingMediaIdType &newModulation_sig);
    void set_sense_update_immediately_func_callback(sense_update_immediately_func_callback _sense_update_immediately_func_callback);
    sense_update_immediately_func_callback m_sense_update_immediately_func_callback;

private:

    QString smdtmpl_key_;  // smdtmpl_123456789

    QString smdtmpl_keyword_;

    /**
     * @brief fieldmedia_
     * the parent fieldmedia pointer
     */
    InstFieldMedia* fieldmedia_ = nullptr;

    InstSensingMediaSettingsBase* settings_ = nullptr;

    InstFieldMediaSensingMediaWorkingMode init_working_mode_ = FMD_WKMD____SLEEP___;

private:

    /**
     * @brief sensing_media_modsigs_ordered_
     * 用于存储感知域的顺序
     */
    QList<SensingMediaIdType> sensing_media_modsigs_ordered_;

    /**
     * @brief smds_map_
     * modsig -> sensing media
     */
    QHash<SensingMediaIdType, InstSensingMedia*> smds_map_;

    /**
     * @brief recycled_smds_
     * 可回收的感知域列表，
     */
    QHash<SensingMediaIdType, bool> recycled_smds_;

    /**
     * @brief multiplier_
     * -1 表示不限制产生感知域的数量
     *
     */
    int multiplier_ = 0;

    QJsonObject m_tmpl_obj;


};

}


#endif // INSTSENSINGMEDIATMPL_H
