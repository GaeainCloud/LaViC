#ifndef INSTAGENT_H
#define INSTAGENT_H

#include "instagent_export_globals.h"
#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QHash>
#include <vector>
#include "InstagentWaypoint.h"
#include "MissionManagers/SplineTaskPackage.h"
#include "MissionManagers/SplineTransitionManager.h"


#include "spline.hpp"
#include "InstagentGlobals.h"
#include "InstFieldMediaGlobals.h"


#include "InstFieldMedia.h"

#include "DynamicsGlobals.h"

#include "head_define.h"

#include <QMutex>
#include <QSet>

namespace ifldmd {
class InstFieldMedia;
class InstSensingMedia;
class ModulationPack;
}

namespace iagnt {
class InstagentAxnScript;
}

namespace ggph {
class GainGraphBase;
}

namespace frqdst {
class FreqHoppingBase;
};

namespace ppgt {
class PropagatorBase;
};

typedef std::function<void (const quint32&,const iagnt::AgentIdType&,const double&, bool)> delay_trigger_set_speed_event_func_callback;

typedef std::function<void (const quint32&,const iagnt::AgentIdType&,const QString&, bool)> delay_trigger_set_action_func_callback;

typedef std::function<void (const iagnt::AgentIdType&, const double &, const double &, const double &, const int &, const double &)> navigate_target_update_callback;

typedef std::function<void (const INT32 &, const UINT64 &, std::vector<std::tuple<UINT32, std::string, std::string> > &&)> dispatch_custom_msgframe_callback;

typedef std::function<void ()> agent_lifespan_clear_func_callback;

typedef std::function<void (const iagnt::AgentIdType&, const iagnt::AgentIdType&, bool)> agent_detach_func_callback;

typedef std::function<void (const iagnt::AgentIdType&, const iagnt::InstagentAxnScript * )> action_exec_trigger_callback;

typedef std::function<bool ()> step_should_abort_func_callback;

#ifdef _MSC_VER

#else
//#include "head_define.h"
//#include <QPair>

namespace std {
template<> struct hash<QPair<iagnt::AgentIdType,ifldmd::SensingMediaIdType>> {
    size_t operator()(const QPair<iagnt::AgentIdType,ifldmd::SensingMediaIdType>& p)const {
        return hash<TYPE_ULID>()(p.first)^ \
               hash<TYPE_ULID>()(p.second);
    }
};
template <>
struct equal_to<QPair<iagnt::AgentIdType,ifldmd::SensingMediaIdType>>{
    bool operator()(const QPair<iagnt::AgentIdType,ifldmd::SensingMediaIdType>& left, const QPair<iagnt::AgentIdType,ifldmd::SensingMediaIdType>& right) const {
        return std::tie(left.first, left.second) == std::tie(right.first, right.second);
    }
};
};
#endif

namespace VariablesSpace {
    class AgentScript;
    class AgentHandle;
};
namespace iagnt {

struct tagSpaceLocation;
class ControlFence;
class TimeSpaceMark;
class PointOfInterest;
class IntelligenceBoard;
class InstagentStopCondition;

class InstagentVariablePool;
class InstagentVariableDefs;
class InstagentAxnScript;
class InstagentOODAScript;
class InstagentScriptBase;
class StateEvaluatorSpaceManager;
class TargetDataFusionerBase;

class ExprtkScriptFunctionPool;

class InstagentsRelation;

class DynamicsBase;
class ResourceSchedulerBase;
class BehaviorTree;

enum InstagentRecovery {

    InstagentRecoveryTransport = 0,
    InstagentRecoveryStriking = 1

};

class Instagent;
class INSTAGENT_EXPORT InstagentInstance : public QObject {

    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    explicit InstagentInstance(Instagent* agent, QObject *parent);
    virtual ~InstagentInstance();
    void base_from_json(const QJsonObject& jo);
    void base_to_json(QJsonObject& jo);


    AgentIdType instagent_id() const;

    /**
     * 与instagent_id功能一致
     */
    AgentIdType agentId() const;

    /**
     * @brief ______update_instagent_id______
     * @param instagent_id
     * InstagentPool may create new Agent and refresh the instagent id
     */
    void ______update_instagent_id______(const AgentIdType &instagent_id);

public:

    //    QList<AgentIdType> subagent_inst_ids_ordered() const;

    //    InstagentInstance* subagent_inst_or_null(const AgentIdType& subagent_id) const;

    //    void add_subagent_inst(InstagentInstance* subagent);

    //    void remove_subagent_inst(const AgentIdType& subagent_id);

    //    void remove_all_subagent_insts();

    Instagent *agent() const;

public:

    QString agentKey() const;
    void setAgentKey(const QString &agentKey);

    QString agentInstId() const;
    void setAgentInstId(const QString &agentInstId);

    QString agentKeyword() const;
    void setAgentKeyword(const QString &agentKeyword);

    QString agentPath() const;
    void setAgentPath(const QString& agentPath);

    QString agentOffsetKey() const;
    void setAgentOffsetKey(const QString &agentOffsetKey);

    QString asmKey() const;
    void setAsmKey(const QString &asmKey);

    QString agentType() const;
    void setAgentType(const QString &agentType);

    QString modelUrlSlim() const;
    void setModelUrlSlim(const QString &modelUrlSlim);

    QString modelUrlFat() const;
    void setModelUrlFat(const QString &modelUrlFat);

    QString modelUrlMedium() const;
    void setModelUrlMedium(const QString &modelUrlMedium);

    QHash<QString, QString> modelUrlSymbols() const;
    void setModelUrlSymbols(const QHash<QString, QString> &modelUrlSymbols);
    QString modelUrlSymbolInUse() const;

    QString agentName() const;
    void setAgentName(const QString &agentName);

    QString agentNameI18n() const;
    void setAgentNameI18n(const QString &agentNameI18n);

    QString agentDesc() const;
    void setAgentDesc(const QString& agentDesc);

    QString entitySignature() const;
    void setEntitySignature(const QString &newEntitySignature);

    QString asmParentPath() const;
    void setAsmParentPath(const QString &newAsmParentPath);


    QString iffcode() const;
    void setIffcode(const QString &newIffcode);

    QString agentLabel() const;
    void setagentLabel(const QString &newagentLabel);

    QStringList clusterCodesjsa() const;
    void setClusterCodesjsa(const QStringList &newClusterCodesjsa);


    /**
     * @brief getOffsetRuntime
     *
     *
     *
     * @param offset_x_rt
     * @param offset_y_rt
     * @param offset_z_rt
     * @param offset_roll_rt
     * @param offset_pitch_rt
     * @param offset_yaw_rf
     */
    bool getOffsetRuntime(double& offset_x_rt,
                          double& offset_y_rt,
                          double& offset_z_rt,
                          double& offset_roll_rt,
                          double& offset_pitch_rt,
                          double& offset_yaw_rf);

    /**
     * @brief setOffsetRuntime
     *
     * 如果实例附着在了其他的实例上，此时会初始化一个偏移量数据，进而执行一个attach命令
     * 实例初始化时，如果是作为一个父级实例的子级实例出现的，此时需要将初始的偏移量值通过本函数更新
     *
     * @param offset_x_rt
     * @param offset_y_rt
     * @param offset_z_rt
     * @param offset_roll_rt
     * @param offset_pitch_rt
     * @param offset_yaw_rf
     */
    bool setOffsetRuntime(const double& offset_x_rt,
                          const double& offset_y_rt,
                          const double& offset_z_rt,
                          const double& offset_roll_rt,
                          const double& offset_pitch_rt,
                          const double& offset_yaw_rf);

    /**
     * @brief resetOffsetRuntime
     * 如果实例detach分离开了附着实例后，偏移量数据就无效了，此时需要将所有偏移数据都置0
     * @param offset_lon_rt
     * @param offset_lat_rt
     * @param offset_hgt_rt
     * @param offset_ref_rt
     * @param offset_roll_rt
     * @param offset_pitch_rt
     * @param offset_yaw_rf
     */
    void resetOffsetRuntime();

    /**
     * @brief isOffsetRuntimeValid
     * 返回偏移量数据是否有效
     * 如果父级附着实例指针不为null返回true，否则返回false
     * @return
     */
    bool isOffsetRuntimeValid();

private:

    Instagent* agent_ = nullptr;

private:

    /**
     * @brief agentKey_
     * 实体标识指纹
     */
    QString agentKey_;


    /**
     * @brief instagent_id_
     * 实体实例ID
     */
    AgentIdType instagent_id_;

    QString agentInstId_;

    QString agentDesc_;

    QString agentKeyword_;

    QString entitySignature_;

    QString agentPath_;

private:

    // the agent assembly offset key
    QString agentOffsetKey_;

    // the assembly key
    QString asmKey_;

    /**
     * @brief asmParentPath_
     * to index instance from root parent to current instance
     * like the structure of file system directory path
     */
    QString asmParentPath_;

    // agent type, instagent/scene
    QString agentType_;

    // model url of slim size
    QString modelUrlSlim_;

    // model url of fat size
    QString modelUrlFat_;

    // model url of medium size
    QString modelUrlMedium_;

    // symbol series -> symbol name
    QHash<QString, QString> modelUrlSymbols_;

    // agent name
    QString agentName_;

    // agent name i18n
    QString agentNameI18n_;

    QString m_iffcode;

    QStringList m_clusterCodesjsa;

    QString m_agentLabel;
private:

    double offset_x_rt_;
    double offset_y_rt_;
    double offset_z_rt_;

    double offset_roll_rt_;
    double offset_pitch_rt_;
    double offset_yaw_rf_;

    //    /**
    //     * @brief subagent_ids_ordered
    //     * 子级agent实例的ID有序列表
    //     */
    //    QList<AgentIdType> subagent_instance_ids_ordered_;

    //    /**
    //     * @brief subagentInstances_
    //     * 子级实例Agent列表
    //     * agentId -> subagent instance
    //     */
    //    QHash<AgentIdType, InstagentInstance*> subagent_instances_;
};












class InstagentWaypointPack;
class InstagentFeatures;
class CommStackReceiver;
class INSTAGENT_EXPORT Instagent : public InstagentInstance
{
    friend class VariablesSpace::AgentScript;
    friend class VariablesSpace::AgentHandle;
    Q_OBJECT
public:
    enum E_LIFESPAN_STATUS:BYTE
    {
        E_LIFESPAN_STATUS_VALID = 0,
        E_LIFESPAN_STATUS_INVALID_STOP_STEP = 1,
        E_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES = 2,
        E_LIFESPAN_STATUS_INVALID = 3,
        E_LIFESPAN_STATUS_CLEAR_RES = 4,
    };
    typedef std::function<void (Instagent*)> instagent_smds_modify_sig_func_callback;
    typedef std::function<void (Instagent*, const ifldmd::SensingMediaIdType &newModulation_sig)> instagent_sense_update_immediately_func_callback;
    explicit Instagent(QObject *parent = nullptr);
    virtual ~Instagent();
    /**
     * @brief from_json
     * 实体初始化操作
     * @param jo
     */
    void from_json(const QJsonObject& jo);
    void to_json(QJsonObject& jo);


    void init_pattern_data(const QJsonObject *jo);
    /////////////////////////////////////////////////////////////////////////////////////
    QMutex * get_instagent_mutux();

    QReadWriteLock *get_oodas_mutex();
    /////////////////////////////////////////////////////////////////////////////////////
    /**
    * 检查是否需要创建非fromjson进行初始化的资源，针对之前退出勒，但又准备使用的instagent
    *
    *
    *
    */
    void check_resource();
    /**
    * 初始化参数，针对同一个instagent ，但传输不同的运行样式时使用
    *
    *
    *
    */
    void init_resource();
    /**
    * 清理通过非fromjson进行初始化的资源，针对instagent完全退出的情况，后续还会可能不会传入新的运行样式进行初始化的情况
    *
    *
    *
    */
    void clear_base_resource();
    /**
    * 创建非fromjson进行初始化的资源，针对之前计划的完全退出，但又准备使用该instagent
    *
    *
    *
    */
    void create_base_resource();
    /**
    * 清理通过fromejson初始化 的 资源，针对instagent暂时退出的情况，后续还会传入新的运行样式进行初始化的情况
    *
    *
    *
    */
    void clear_reuse_resource();

    void clear_reuse_resource_exclude_dynamics();
    /**
    * 清理所有的资源，针对instagent完全退出的情况
    *
    *
    *
    */
    void clear_all_resource();
    /////////////////////////////////////////////////////////////////////////////////////
    /**
     * @brief agent_instance
     * 获取积累实例
     * @return
     */
    InstagentInstance* agent_instance();

public:

    // 操作动力学

    DynamicsBase* current_dynamics_or_null();

    /**
     * @brief update_runtime_waypoints
     * 更新主航线运行时航路点
     *
     * @param wpkjo
     */
    void update_current_dynamics_runtime_waypoints(const QJsonObject &wpkjo);

    /*
     * 将运行样式中的多条航路点添加
    */
    void append_runtime_waypoints(const QString &wpkname, const QJsonObject &wpkjo);

    /**
     * @brief dynamics_or_null
     * 使用关键字获取某个动力学
     * @param dynamics_keyword
     * @return
     */
    DynamicsBase* dynamics_or_null(const QString& dynamics_keyword);

    /**
     * @brief prepare
     * 准备实体基本信息
     * @param errors
     */
    void prepare(QStringList& errors);

    /**
     * @brief step
     *
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void step(double &lon,
              double &lat,
              double &hgt,
              int &ref,
              double &roll,
              double &pitch,
              double &azimuth);
    bool should_abort_current_step() const;


    void refresh_fieldmedia(double &lon,
                            double &lat,
                            double &hgt,
                            int &ref,
                            bool honor_step_abort = true);


    double current_total_distance();
    double summary_total_distance();
private:

    /**
     * @brief _position_attitude_wrt_parent
     * 计算相对于父级的角度
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void _position_attitude_wrt_parent(double &lon,
                                       double &lat,
                                       double &hgt,
                                       int &ref,
                                       double &roll,
                                       double &pitch,
                                       double &azimuth);


    void prev_position_attitude_wrt_parent(double &lon,
                                           double &lat,
                                           double &hgt,
                                           int &ref,
                                           double &roll,
                                           double &pitch,
                                           double &azimuth);

    /**
     * Resolve the world pose that a mounted child must keep when it detaches.
     * Runtime pose is preferred. If the parent dynamics has already completed
     * and no longer exposes a position, fall back to the active configured
     * waypoint instead of passing uninitialized coordinates to the new
     * dynamics.
     */
    bool resolve_detach_pose(Instagent *detach_parent,
                             double &lon,
                             double &lat,
                             double &hgt,
                             int &ref,
                             double &roll,
                             double &pitch,
                             double &azimuth,
                             double &speed,
                             QString &source);

    /**
     * Keep the last usable world pose across dynamics/course teardown.  Some
     * completed agents remain queryable for lifecycle/OODA consumers after
     * clear_reuse_resource() has released their dynamics.  Without this cache
     * those callers receive their zero-initialized output arguments and treat
     * (0, 0) as a real target location.
     */
    void reset_last_valid_world_pose();
    bool stabilize_world_position(double &lon,
                                  double &lat,
                                  double &hgt,
                                  int &ref);
    bool stabilize_world_attitude(double &roll,
                                  double &pitch,
                                  double &azimuth);

public:


    /**
     * @brief position
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    void position(double& lon,
                  double& lat,
                  double& hgt,
                  int& ref
                  );

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void attitude(double& roll,
                  double& pitch,
                  double& azimuth);



    /**
     * @brief position
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    void prev_position(double& lon,
                       double& lat,
                       double& hgt,
                       int& ref
                       );

    /**
     * @brief attitude
     * 获取当前姿态，原理同step
     * @param roll
     * @param pitch
     * @param azimuth
     */
    void prev_attitude(double& roll,
                       double& pitch,
                       double& azimuth);



    /**
     * @brief shift_dynamics
     * 切换动力学并准备
     * @param dynamics_keyword
     */
    void shift_dynamics(const QString& dynamics_keyword);

    /**
     * @brief shift_dynamics_by_default_category
     * @param dyn_keyword
     */
    void shift_dynamics_by_default_category(iagnt::DynamicsCategory category);

    /**
     * @brief prepare_dynamics
     * 切换动力学并准备
     * @param errors
     */
    void prepare_dynamics(QStringList& errors);

    /**
     * @brief lifespan_status
     * @return
     */
    iagnt::AgentLifeSpan lifespan_status();
public:

    ggph::GainGraphBase* get_gaingraph(const UINT64& sensingmediaId, const int& index);

    ggph::GainGraphBase* gaingraph_or_null(const QString &rschedulerKeyword);

    QStringList gaingraph_keywords_ordered();

    void add_gaingraph(const QString& rschedulerKeyword, ggph::GainGraphBase* rscheduler);

    void remove_gaingraph(const QString& rschedulerKeyword);

    void remove_all_gaingraphs();
public:

    ppgt::PropagatorBase* get_propagator(const UINT64& sensingmediaId, const int& index);

    ppgt::PropagatorBase* propagator_or_null(const QString& rschedulerKeyword);

    QStringList propagator_keywords_ordered();

    void add_propagator(const QString& rschedulerKeyword, ppgt::PropagatorBase* rscheduler);

    void remove_propagator(const QString& rschedulerKeyword);

    void remove_all_propagators();

public:
    frqdst::FreqHoppingBase* get_freqhopping(const UINT64& sensingmediaId, const int& index);

    frqdst::FreqHoppingBase* freqhopping_or_null(const QString& rschedulerKeyword);

    QStringList freqhopping_keywords_ordered();

    void add_freqhopping(const QString& rschedulerKeyword, frqdst::FreqHoppingBase* rscheduler);

    void remove_freqhopping(const QString& rschedulerKeyword);

    void remove_all_freqhopping();
public:

    ResourceSchedulerBase* rscheduler_or_null(const QString& rschedulerKeyword);

    QStringList rscheduler_keywords_ordered();

    void add_rscheduler(const QString& rschedulerKeyword, ResourceSchedulerBase* rscheduler);

    void remove_rscheduler(const QString& rschedulerKeyword);

    void remove_all_rschedulers();

public:

    /**
     * @brief register_visitor_agent
     * 注册造访agent的POI
     * @param visitorAgentId
     * @param visitingPoiKeyword
     */
    void register_visitor_agent_poi(const QString& visitorAgentId,
                                    const QString& visitingPoiKeyword,
                                    const arma::vec4& location);

    /**
     * @brief unregister_visitor_agent_poi
     * 反注册造访agent的POI
     * @param visitorAgentId
     */
    void unregister_visitor_agent_poi(const QString& visitorAgentId);

    /**
     * @brief get_visitor_agent_poi
     * @param visitorAgentId
     * @return
     */
    QPair<QString, arma::vec4> get_visitor_agent_poi(const QString& visitorAgentId);

public:

    /**
     * @brief recovery_properties
     * 略
     * @return
     */
    InstagentRecovery recovery_properties() const;

    /**
     * @brief set_recovery_properties\
     * 略
     * @param newRecovery_properties
     */
    void set_recovery_properties(InstagentRecovery newRecovery_properties);

    /**
     * @brief attach
     * 当前实体与另外一个实体结合，当前实体作为另外一个实体的父级实体存在，有用的场景：
     * 1. 舰载机降落
     * 2. 人员上船
     * 3. 人员搬运物体
     * 4. 其他结合后共享父级位置刷新的情况
     * @param child_agent_id, 将当前的实体设定为child_agent_id的父级实体
     * 例如child_agent_id代表实体降落在当前实体上有：this->attach(child_agent_id);
     */
    static void attach(const AgentIdType& parent_agent_id,const AgentIdType& child_agent_id);

    /**
     * @brief move_mounting_offsets
     * 移动相对于父级的坐标偏移量
     * mounting_offset_x_
     * mounting_offset_y_
     * mounting_offset_z_
     * 用于模拟飞机降落后，在甲板上的运动，两栖登陆艇在母船内的运动，人员在某些装备上的相对运动
     *
     */
    void move_mounting_offsets();

    /**
     * @brief detach
     * 用于快速分离新的实体，通过构造新的实体可以用于一些非常 有用的场景：
     * 1. 舰载机起飞
     * 2. 人员登陆下船
     * 3. 弹发射
     * 4. 发炮/射击
     * 5. 投掷
     * 6. 其他分离后出现新的实体的情况
     * @param child_agent_id, 要操作的child_agent_id，如果没有则会新建一个ID
     * @param dynKeyword 新的实体的主运动路径关键字
     * @param wpkKeyword 新的实体的主运动路径关键字
     * 当前实体释放一个新的实体child_agent_id出去，使用新的实体ID，如果有这个ID，则返回的是实体池中的实体，并刷新其路径
     * 否则构造新实体，赋值ID并刷新其路径
     *
     * @return
     */
    static void detach(const AgentIdType &parent_agent_id,
                       const AgentIdType& child_agent_id,
                       const QString& dynKeyword,
                       const QString& wpkKeyword,
                       bool bappendtargettowaypoint = false);

    static void detach_to_location(const AgentIdType &parent_agent_id,
                                   const AgentIdType& child_agent_id,
                                   const QString& dynKeyword,
                                   const QString& wpkKeyword,
                                   const iagnt::tagSpaceLocation * plocation);

    static void detach_to_dyn_shift_mode_params(const AgentIdType &child_agent_id,
                                                const QString &dynKeyword,
                                                const int& mode,
                                                const std::vector<double> &params,
                                                const bool &immediately,
                                                const bool & bShift_dyn = false);

    void trigger_detach_callback(const iagnt::AgentIdType& child_agent_id,const iagnt::AgentIdType& parent_agent_id, bool bdetach);

    friend class InstagentPool;

    iagnt::Instagent *mounting_parent();
    iagnt::Instagent *prev_valid_mounting_parent();
    void set_mounting_parent(iagnt::Instagent *newMounting_parent);

    void set_mounting_childs(iagnt::AgentIdType new_mounting_child_agentid, iagnt::Instagent *new_mounting_child);
    iagnt::Instagent * get_mounting_child(iagnt::AgentIdType new_mounting_child_agentid);
    std::vector<iagnt::AgentIdType> get_mounting_childs();

    InstagentFeatures *features();

public:


    /**
     * @brief insert_fieldmedia
     * 场域实例化过程
     * @param fieldmedia
     * @return
     */
    ifldmd::FieldMediaIndexType insert_fieldmedia(ifldmd::InstFieldMedia* fieldmedia);
    bool remove_fieldmedia(ifldmd::FieldMediaIndexType ifldmd);
    ifldmd::FieldMediaIndexTypes fieldmedias_list();
    ifldmd::InstFieldMedia* fieldmedia_or_null(ifldmd::FieldMediaIndexType ifldmd);
    ifldmd::InstFieldMedia* fieldmedia_or_null_by_fieldkey(const QString &sfldkey);
    ifldmd::InstFieldMedia* fieldmedia_or_null_by_fieldkeyword(const QString &sfldkeyword);
    ifldmd::FieldMediaIndexType fieldmedia_index_by_sensingmedia_modsig(ifldmd::SensingMediaIdType ismd);
    ifldmd::InstSensingMedia* sensingmedia_or_null(ifldmd::SensingMediaIdType ismd);
    ifldmd::InstSensingMedia* sensingmedia_or_null_by_fieldkey_tmplsig_modsig(const QString &sfldkey,
                                                                              const QString& smdtmplkey,
                                                                              const ifldmd::SensingMediaIdType &modsig);

    ifldmd::InstSensingMedia* sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(const QString &sfldkey,
                                                                                         const QString& smdtmplkey,
                                                                                         const uint64_t & agentid,
                                                                                         const ifldmd::SensingMediaIdType &associationmodsig);


    bool is_effects_empty();
    bool is_effect_contains_agentid(const AgentIdType& effect_agentid);
    bool is_effect_contains(const AgentIdType& effect_agentid, const ifldmd::SensingMediaIdType &effect_agent_sesingid);
    void add_effects(const AgentIdType& effect_agentid, const ifldmd::SensingMediaIdType &effect_agent_sesingid);
    void remove_effects(const AgentIdType& effect_agentid, const ifldmd::SensingMediaIdType &effect_agent_sesingid);
    void clear_effects();
    /**
     * @brief fieldmedia_index_by_keyword
     * get field media index by field media keyword
     * @param fldmdkwd
     * @param ok, successfully found fldmdkwd
     * @return
     */
    ifldmd::FieldMediaIndexType fieldmedia_index_by_keyword(const QString& fldmdkwd, bool& ok);

public:

    /**
     * @brief add_sensingmedia_index
     * add sensingmedia index if not found
     * @param ismd
     * @param ifldmd
     * @param smdtmplkey
     */
    void add_sensingmedia_index(ifldmd::SensingMediaIdType ismd,
                                ifldmd::FieldMediaIndexType ifldmd,
                                QString smdtmplkey,
                                ifldmd::WAVE_PTY_USAGE_TYPE new_usage_type);

    /**
     * @brief remove_sensingmedia_index
     * remove sensingmedia index if found
     * @param ismd
     */
    void remove_sensingmedia_index(ifldmd::SensingMediaIdType ismd);

    /**
     * @brief get_sensingmedia_index
     * @param ismd
     * @param tuple
     * @return true if found, else false
     */
    bool get_sensingmedia_index(ifldmd::SensingMediaIdType ismd,
                                std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE>& tuple);

    void swap_sensingmedia_index(ifldmd::SensingMediaIdType ismdold,
                                 ifldmd::SensingMediaIdType ismdnew,
                                 ifldmd::WAVE_PTY_USAGE_TYPE new_usage_type);


public:
    /**
     * @brief feedback_APaB_for_spaceoverlap_only
     * @param fldmd_src_agent_A_lon
     * @param fldmd_src_agent_A_lat
     * @param fldmd_src_agent_A_hgt
     * @param fldmd_src_agent_A_ref
     * @param poiKeySig
     * @param agent_A_id
     * @param fldmd_src_agent_B_lon
     * @param fldmd_src_agent_B_lat
     * @param fldmd_src_agent_B_hgt
     * @param fldmd_src_agent_B_ref
     * @param agent_B_id
     * @param distance_AB
     * @param fldmd_src_wave_A_info
     */
    void feedback_APaB_for_spaceoverlap_only(const double& fldmd_src_agent_poi_lon,
                                             const double& fldmd_src_agent_poi_lat,
                                             const double& fldmd_src_agent_poi_hgt,
                                             const int     fldmd_src_agent_poi_ref,
                                             const QString& poiKeySig,
                                             const quint64& agent_A_id,
                                             const double& fldmd_src_agent_B_lon,
                                             const double& fldmd_src_agent_B_lat,
                                             const double& fldmd_src_agent_B_hgt,
                                             const int     fldmd_src_agent_B_ref,
                                             const quint64& agent_B_id,
                                             const double distance_AB,
                                             const transdata_sensorposinfo& fldmd_src_wave_A_info,
                                             const int fbb_event);

    /**
     * @brief feedback_to_agent_B
     *
     * A实体释放出感知域来，交给Gaeactor，Gaeactor刷新B位置，检测到A与B产生碰撞后，会将碰撞信息反馈给B，告知B：
     * 1. 发射源A位置fldmd_src_agent_A_lon,lat,hgt,ref
     * 2. A发射出来的场中携带的物理场信息fldmd_src_wave_A_info
     * 此时A给到B后，会找到合适的响应OODA模块，OODA模块中会继续调用其中的动作调用逻辑
     *
     * @param fldmd_src_agent_A_lon
     * @param fldmd_src_agent_A_lat
     * @param fldmd_src_agent_A_hgt
     * @param fldmd_src_agent_A_ref
     * @param fldmd_src_wave_A_info
     */
    void feedback_to_agent_B(const double& fldmd_src_agent_A_lon,
                             const double& fldmd_src_agent_A_lat,
                             const double& fldmd_src_agent_A_hgt,
                             const int     fldmd_src_agent_A_ref,
                             const double &fldmd_src_agent_A_simtime,
                             const quint64& agent_A_id,
                             const double distance_AB,
                             const transdata_sensorposinfo& fldmd_src_wave_A_info
                             );

    void do_ooda_reevaluate(const UINT8 &PARAM_wave_usage);


    void update_A_alpha_B_to_sensorcluster_input(const EVENT_INFO &_eventinfo, const quint64 &timestamp, E_EVENT_MODE bValid);



    ifldmd::ModulationPack *modpack();

    InstagentStopCondition *stop_cond() const;

    /**
     * @brief ib
     * 获取情报板，如果没有启动情报板，那么返回空指针
     * @return
     */
    IntelligenceBoard* intelligenceboard_or_null();

    void pause();
    void resume();

    double speed();
    double speed_last_nonzero();
    void set_delay_trigger_speed(double newSpeed,quint32 delay_time_out_ms = 0);
    void set_speed(double newSpeed);
    /**
     * @brief 当前是否存在建筑碰撞预警。
     * @return true 表示预警有效。
     */
    bool collision_warning_valid();
    /**
     * @brief 获取最近一次预警碰撞距离（米）。
     * @return 若无预警返回 -1.0。
     */
    double collision_warning_distance();
    /**
     * @brief 获取最近一次预警碰撞方向角（度，北为0顺时针）。
     * @return 若无预警返回 0.0。
     */
    double collision_warning_azimuth();
    /**
     * @brief 更新预警碰撞信息。
     * @param valid 预警是否有效。
     * @param distance_m 预警距离（米）。
     * @param azimuth_deg 预警方向角（度，北为0顺时针）。
     */
    void update_collision_warning_info(bool valid, double distance_m, double azimuth_deg);

    void set_delay_trigger_action(const QString &actionname,quint32 delay_time_out_ms = 0);


    void set_dispatch_custom_msgframe(const INT32 &messagecode,
                                      const UINT64 &agentId,
                                      std::vector<std::tuple<UINT32, std::string, std::string>> &&elements);

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    void updateEvaluatorSpace(const QString &statename, const QString& setval);
    void updateEvaluatorSpace(const QString &statename, const double& setval);
#endif

public:
    void set_smds_modify_sig_func_callback(instagent_smds_modify_sig_func_callback _instagent_smds_modify_sig_func_callback);
    void deal_smds_modify_sig_func_callback();
    instagent_smds_modify_sig_func_callback m_instagent_smds_modify_sig_func_callback;

    void deal_sense_update_immediately_func_callback(const ifldmd::SensingMediaIdType &newModulation_sig);
    void set_sense_update_immediately_func_callback(instagent_sense_update_immediately_func_callback _instagent_sense_update_immediately_func_callback);
    instagent_sense_update_immediately_func_callback m_instagent_sense_update_immediately_func_callback;

    void set_delay_trigger_set_speed_event_func_callback(delay_trigger_set_speed_event_func_callback _delay_trigger_set_speed_event_func_callback);
    delay_trigger_set_speed_event_func_callback m_delay_trigger_set_speed_event_func_callback;

    void set_dispatch_custom_msgframe_callback(dispatch_custom_msgframe_callback _dispatch_custom_msgframe_callback);
    dispatch_custom_msgframe_callback m_dispatch_custom_msgframe_callback;


    void set_navigate_target_update_callback(navigate_target_update_callback _navigate_target_update_callback);
    navigate_target_update_callback m_navigate_target_update_callback;

    void set_delay_trigger_set_action_func_callback(delay_trigger_set_action_func_callback _delay_trigger_set_action_func_callback);
    delay_trigger_set_action_func_callback m_delay_trigger_set_action_func_callback;

    void set_agent_lifespan_clear_func_callback(agent_lifespan_clear_func_callback _agent_lifespan_clear_func_callback);
    agent_lifespan_clear_func_callback m_agent_lifespan_clear_func_callback;

    void set_agent_detach_callback(agent_detach_func_callback _agent_detach_func_callback);
    agent_detach_func_callback m_agent_detach_func_callback;

    void set_action_exec_trigger_callback(action_exec_trigger_callback _action_exec_trigger_callback);
    action_exec_trigger_callback m_action_exec_trigger_callback;

    void set_step_should_abort_func_callback(step_should_abort_func_callback _step_should_abort_func_callback);
    step_should_abort_func_callback m_step_should_abort_func_callback;


private:

    void init_share_variable();
    void reset_share_variable();

public:

    bool missionable();
    void set_missionable(bool newMissionable);

    bool operatable();
    void set_operatable(bool newOperatable);

    InstagentVariableDefs *vardefs() const;

    InstagentVariablePool *varpool() const;

    /**
     * @brief axn_ids_ordered
     * 动作ID列表，可以过滤那些激活后的动作ID列表
     * @param activated_only
     * @return
     */
    QList<ScriptEngineIdType> axn_ids_ordered(bool activated_only = false);

    /**
     * @brief axn_or_nullptr
     * 通过axnid获取Action指纹，进而通过action->reevaluate();实现动作触发
     * @param axnid
     * @return
     */
    InstagentAxnScript* axn_or_null(const ScriptEngineIdType& axnid);

    /**
     * @brief axn_or_null
     * 通过动作的关键字axnKeyword获得action对象
     * @param axnKeyword
     * @return
     */
    InstagentAxnScript* axn_or_null(const QString& axnKeyword);

    /**
     * @brief do_action
     * 执行动作
     * @param axnid
     */
    void do_action(const ScriptEngineIdType& axnid);

    /**
     * @brief do_action
     * 执行动作
     * @param axnKeyword
     */
    void do_action(const QString& axnKeyword);

    /**
     * @brief do_action_ex
     * 执行携带用户参数的动作
     * @param axnKeyword
     * @param paramsjo
     */
    void do_action_ex(const QString& axnKeyword, const QJsonObject& paramsjo);

    /**
     * @brief ooda_ids_ordered
     * OODA ID列表，可以过滤那些激活后的OODA ID列表
     * @param activated_only
     * @return
     */
    QList<ScriptEngineIdType> ooda_ids_ordered(bool activated_only = false);

    /**
     * @brief ooda_or_null
     * 通过oodaid获取OODA指纹，进而通过ooda->reevaluate();实现动作触发
     * @param oodaid
     * @return
     */
    InstagentOODAScript* ooda_or_null(const ScriptEngineIdType& oodaid);

    /**
     * @brief do_ooda
     * 执行OODA
     * @param oodaid
     */
    void do_ooda(const ScriptEngineIdType& oodaid);

private:

    /**
     * @brief waypoints_version
     * 如果agent_jo中waypoints字段下都是array，直接是航路点数据的，那么
     * 返回 0，这个版本的waypoints是最初版本
     * 如果agent_jo中waypoints字段下都是object，都是waypoint pack字段，那么
     * 返回 1，这个版本的waypoints是包含了waypoint pack的字段object array
     * @param agent_jo
     * @return -1, 存在解析问题
     *          0, 解析到的是version 0，只包含一条航路
     *          1, 解析到的是version 1，包含多个waypoint pack类型，其中有一条rootInit类型航路
     */
    AgentWaypointsVersion waypoints_version(const QJsonObject& agent_jo);

private:

    /**
     * @brief ___init_ib___
     */
    void ___init_ib___();

private:

    int _create_new_fieldmedia_id();

private:

    void ___load_axns___(const QJsonObject& jo);
    void ___load_oodas___(const QJsonObject& jo);

    void ___save_axns___(QJsonObject& jo);
    void ___save_oodas___(QJsonObject& jo);

    void ___prepare_axns___(QStringList& errors);
    void ___prepare_oodas___(QStringList& errors);

    void ___script_init_share_variable__(InstagentScriptBase* pscript);

    void ___script_init_share_function__(InstagentScriptBase* pscript);

    void ___axns_script_init_axn_vardefaults__(InstagentAxnScript *pscript);

private:

    void __load_vardefs__(const QJsonObject& jo);
    void __save_vardefs__(QJsonObject& jo);

    void __load_varpool__(const QJsonObject& jo);
    void __save_varpool__( QJsonObject& jo);

    void __load_default_dynamics__(const QJsonObject& jo);
    void __save_default_dynamics__(QJsonObject& jo);

    void __load_behavior_trees__(const QJsonObject& jo);
    void __save_behavior_trees__(QJsonObject& jo);

public:

    QString current_dynamics_keyname();
    void set_current_dynamics_keyword(const QString &dynKeyword);

    /**
     * @brief dynkeyword_of_category
     * @return 返回第一个属于默认类型的动力学的关键字
     * 如果没有任何类型匹配，返回空指针
     */
    QString dynkeyword_of_category(iagnt::DynamicsCategory category);

    bool navigatable();
    void set_navigatable(bool new_navigatable);

    bool locatable();
    void set_locatable(bool newLocatable);

    bool freelanceable();
    void set_freelanceable(bool newFreelanceable);

    double azimuth0();
    void set_azimuth0(const double & newAzimuth0);

    bool dynamics_prepared() const;
    void set_dynamics_prepared(bool bprepared);


    QString init_dynamics();
    void set_init_dynamics(const QString &_init_dynamics_);




public:

    double runtime_delta_t();
    void set_runtime_delta_t(const double & new_runtime_delta_t);
    void set_one_second_sim_step_second(const uint64_t & new_runtime_delta_t);
    void set_step_interval(const UINT32 & new_runtime_delta_t);


    const uint64_t& one_second_sim_step_second() const;
    const UINT32& step_interval() const;

    double runtime_t();
    void set_runtime_t(const double & new_runtime_t_);

    double runtime_d();
    void set_runtime_d(const double & new_runtime_d_);

    /**
     * @brief increment_runtime_t
     * runtime_t = runtime_t + runtime_delta_t
     */
    void increment_runtime_t();

    void increment_runtime_d(const double & delta_d);


    double attach_runtime_t();
    void set_attach_runtime_t(const double & new_runtime_t_);

    double attach_runtime_d();
    void set_attach_runtime_d(const double & new_runtime_d_);

    /**
     * @brief increment_runtime_t
     * runtime_t = runtime_t + runtime_delta_t
     */
    void increment_attach_runtime_t();

    void increment_attach_runtime_d(const double & delta_d);


public:

    // utilities function for waypoints
    QStringList wpkkeys_ordered();

    // get one waypoint pack
    InstagentWaypointPack* wpk_or_null(const QString& wpkKey);

    InstagentWaypointPack* wpk_by_keyword_or_null(const QString& wpkKey);

    // add a new wpk
    void add_wpk(InstagentWaypointPack* wpk);

    // remove a wpk
    void remove_wpk(const QString& wpkKey);

    // remove all wpks
    void remove_all_wpks();

    QStringList wpkkeys_ordered_pattern();

    // get one waypoint pack
    InstagentWaypointPack* wpk_pattern_or_null(const QString& wpkKey);

    InstagentWaypointPack* wpk_pattern_by_keyword_or_null(const QString& wpkKey);

    // add a new wpk
    void add_wpk_pattern(InstagentWaypointPack* wpk);

    // remove a wpk
    void remove_wpk_pattern(const QString& wpkKey);

    // remove all wpks
    void remove_all_wpks_pattern();

    uint32_t get_waypointsIndexActive();
    void set_waypointsIndexActive(uint32_t _waypointsIndexActive);

    int32_t shift_waypointsIndex_to_active(const uint32_t& new_waypointsIndexActive);

public:

    // utilities function for POIs

    // get all poi keys
    QStringList poi_keys_ordered();

    // get one poi by key
    PointOfInterest* poi_or_null(const QString& poiKey);

    // get one poi by keyword
    PointOfInterest* poi_or_null_by_keyword(const QString& poiKeyword);

    // add a new poi
    void add_poi(PointOfInterest* poi);

    // remove a poi
    void remove_poi(const QString& poiKey);

    // remove all pois
    void remove_all_pois();

public:

    // get all fence keys
    QStringList fence_keys_ordered();

    // get one fence by key
    ControlFence* fence_or_null(const QString& fenceKey);

    // get one fence by keyword
    ControlFence* fence_or_null_by_keyword(const QString& fenceKeyword);

    // add a new fence
    void add_fence(ControlFence* fence);

    // remove a fence
    void remove_fence(const QString& poiKey);

    // remove all fences
    void remove_all_fences();

public:

    // get all time space marks
    QStringList tsmark_keys_ordered();

    // get one time space mark by key
    TimeSpaceMark* tsmark_or_null(const QString& tsmKey);

    // add a new time space mark
    void add_tsmark(TimeSpaceMark* tsm);

    // remove a time space mark
    void remove_tsmark(const QString& tsmKey);

    // remove all time space marks
    void remove_all_tsmarks();

public:

    void update_event_record(const EVENT_KEY_TYPE &eventtitle, E_EVENT_MODE eEventType);


    AgentIdType get_event_occupy_agent_id(const AgentIdType &poiid);
    void set_event_occupy_agent_id(const AgentIdType &poiid,const AgentIdType& agentid);
    void remove_event_occupy_agent_id(const AgentIdType &poiid,const AgentIdType& agentid);

public:

    std::unordered_map<ifldmd::SensingMediaIdType, std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE> > sensingmedia_indexes();

public:

    void slotProcessCommRecvString(const QString& agentIdSnd,
                                   const QString& agentIdRcv,
                                   const QString &topic,
                                   const QString &subtopic,
                                   const QString &params);

    void slotProcessCommRecvNumber(const QString& agentIdSnd,
                                   const QString& agentIdRcv,
                                   const QString &topic,
                                   const QString &subtopic,
                                   const double &params);

    void slotProcessCommRecvPosition(const QString& agentIdSnd,
                                     const QString& agentIdRcv,
                                     const QString &topic,
                                     const QString &subtopic,
                                     const double &x,
                                     const double &y,
                                     const double &z,
                                     const double &sim_timestamp);

    void slotProcessCommRecvLocation(const QString& agentIdSnd,
                                     const QString& agentIdRcv,
                                     const QString &topic,
                                     const QString &subtopic,
                                     const double &lon,
                                     const double &lat,
                                     const double &hgt,
                                     const int& ref,
                                     const double& sim_timestamp);

    bool slotProcessCommStackRecvFrame(const QString& agentIdSnd,
                                       const QString& agentIdRcv,
                                       const QString& cmmstkUsage,
                                       const QString& engineKeyedName,
                                       const QString& frameHexTxt);

    bool navigate(const double &tgtlon,
                  const double &tgtlat,
                  const double &tgthgt,
                  const int &tgtref,
                  const double &sim_timestamp);
private:

    void processCommRecvCore(const QString& agentIdSnd,
                             const QString& agentIdRcv,
                             const QString &topic,
                             const QString &subtopic,
                             const QJsonValue &params);

public:

    QStringList asm_relation_keys_ordered();

    InstagentsRelation* asm_relation_or_null(const QString& asmKey);

    bool add_asm_relation(InstagentsRelation* asm_relation);

    bool remove_asm_relation(const QString& asmKey);

    // remove all asm_relation
    void remove_all_asm_relation();


public:

    void clear_prestep_waypoints();

    void prestep_waypoint_except_size(int sz);
    void update_prestep_waypoint_size(int sz);


    /**
     * @brief update_prestep_waypoint
     * index尺寸要小于prestep_waypoints_valid_size_方能将点写入到数据包中
     * @param index
     * @param lon
     * @param lat
     * @param hgt
     * @param ref
     */
    void update_prestep_waypoint(int index, double lon, double lat, double hgt, int ref);

    const std::vector<arma::vec4>& prestep_waypoints() const;

    int prestep_waypoints_except_size();
    int prestep_waypoints_valid_size();

    double dynamics_predicted_distance();

    void update_dynamics_predicted_distance(const double dyn_predicted_dist);


    bool is_curr_speed_zero();
private:

    void __load_asm_relations__(const QJsonObject& jo);
    void __save_asm_relations__(QJsonObject& jo);

private:

    // preset properties
    InstagentRecovery recovery_properties_ = InstagentRecoveryTransport;



private:

    struct LastValidWorldPose {
        bool has_position = false;
        double lon = 0.0;
        double lat = 0.0;
        double hgt = 0.0;
        int ref = 0;

        bool has_attitude = false;
        double roll = 0.0;
        double pitch = 0.0;
        double azimuth = 0.0;
    };

    QReadWriteLock m_last_valid_world_pose_mutex;
    LastValidWorldPose m_last_valid_world_pose;

private:

    /**
     * @brief mounting_parent_
     * 加载父级agent
     */
    QReadWriteLock m_mounting_parent_mutex;
    iagnt::Instagent* mounting_parent_ = nullptr;
    iagnt::Instagent* prev_valid_mounting_parent_ = nullptr;


    QReadWriteLock m_mounting_childs_mutex;
    std::unordered_map<AgentIdType, iagnt::Instagent*> mounting_childs_;



    /**
     * @brief features_
     */
    QReadWriteLock m_features_mutex;
    InstagentFeatures* features_ = nullptr;

private:

    typedef class speed_package {

    public:

        void set_speed_expected(double spd);

        double speed_rt() const;

        double speed_last_nonzero() const;

    private:

        /**
         * @brief speed_
         * 标量速度数据
         * 用于执行航路点时对于速度的设置
         * 如果速度 < 1E-20(例如speed == 0)，那么可以认为实体没有运动
         * 如果速度 > 1E-20(例如speed == 5)，那么可以认为实体在运动中
         */
        double speed_expected_ = 0;

        double speed_rt_ = 0.0;

        qint64 speed_rt_update_time_ = 0;

        double speed_last_nonzero_ = 0;

    } speed_package_t;

    QReadWriteLock m_spdpk_mutex;
    speed_package_t spdpk_;

private:
    QReadWriteLock m_collision_warning_mutex;
    bool collision_warning_valid_ = false;
    double collision_warning_distance_m_ = -1.0;
    double collision_warning_azimuth_deg_ = 0.0;

private:

    /**
     * @brief runtime_dt_
     * 单步解算时间步长 单位秒s
     */
    QReadWriteLock m_runtime_delta_t_mutex;
    double runtime_delta_t_ = 1.0;

    uint64_t m_one_second_sim_step_second = 0;
    UINT32 m_step_interval = 0;

    /**
     * @brief runtime_delat_t_min_
     * 最小迭代步长不能小于0.001
     */
    const double runtime_delat_t_min_ = 0.001;

    /**
     * @brief runtime_t_
     * 解算之间流逝时间 单位秒s
     */
    QReadWriteLock m_runtime_t_mutex;
    double runtime_t_ = 0.0;

    QReadWriteLock m_rundistance_mutex;
    double m_rundistance = 0.0;

    /**
     * @brief runtime_t_
     * 解算之间流逝时间 (无挂载状态，自我运行的实体) 单位秒s
     */
    QReadWriteLock m_attach_runtime_t_mutex;
    double attach_runtime_t_ = 0.0;


    QReadWriteLock m_attach_rundistance_mutex;
    double m_attach_rundistance = 0.0;

private:
    std::atomic_int prestep_waypoints_except_size_ = 0;

    std::atomic_int prestep_waypoints_valid_size_ = 0;
    QReadWriteLock prestep_waypoints_mtx_;
    std::vector<arma::vec4> prestep_waypoints_;

private:

    /**
     * @brief azimuth0_
     * 初始方位角
     */
    QReadWriteLock m_azimuth0_mutex;
    double azimuth0_ = 0.0;


private:

    QReadWriteLock m_freelanceable_mutex;
    bool freelanceable_ = false;

    QReadWriteLock m_navigatable_mutex;
    bool navigatable_ = false;

    QReadWriteLock m_missionable_mutex;
    bool missionable_ = false;

    QReadWriteLock m_locatable_mutex;
    bool locatable_ = false;

    QReadWriteLock m_operatable_mutex;
    bool operatable_ = false;

    /**
     * @brief current_dynamics_keyword_
     * 将会使用插件在配置中通过Instagent中的关键字进行引用,表示当前正在运行的动力学关键字
     */
    QReadWriteLock m_current_dynamics_keyword_mutex;
    QString current_dynamics_keyword_ = QString();


    /**
     * @brief init_dynamics_
     * initial dynamics
     */
    QReadWriteLock m_init_dynamics_mutex;
    QString init_dynamics_;

    /**
     * @brief dynamics_predicted_distance_
     * 动力学预测距离量
     */
    QReadWriteLock m_dynamics_predicted_distance_mutex;
    double dynamics_predicted_distance_ = 50.0;

    QReadWriteLock m_dynamics_map_mutex;
    /**
     * @brief dynamics_keywords_ordered_
     *
     */
    std::unordered_map<QString, QStringList> dynamics_map_keywwords_ordered_;

    //    QString mission_dynamics_signature_ = default_mission_dyanmics_signature;
    //    QString freelance_dynamics_signature_ = default_freelance_dynamics_signature;
    //    QString navigation_dynamics_signature_ = default_navigation_dynamics_signature;
    //    QString immobility_dynamics_signature_ = default_immobility_dynamics_signature;

    // 动力学
    /**
     * @brief dynamics_map_
     * 动力学系统驱动表，一个实体可以选择在多个动力学之间进行切换
     * 动力学之间切换实现各种复杂的实体运行特性
     * dynamics keyname --> dynamics object
     */
    std::unordered_map<QString, DynamicsBase*> dynamics_map_;

    /**
     * @brief dynamics_prepared_
     */
    std::atomic_bool dynamics_prepared_ = false;

    /**
     * @brief dynamics_keyword_in_category_
     * 根据动力学分类做的映射管理
     * 展示一个类别只存储一个，表示默认动力学名称
     */
    std::unordered_map<iagnt::DynamicsCategory, QStringList> dynamics_keyword_in_category_;


private:
    QReadWriteLock m_fieldmedias_mutex;
    /**
     * @brief fieldmedia_indices_
     * fieldmedia indices
     */
    QList<ifldmd::FieldMediaIndexType> fieldmedia_indices_ordered_;

    /**
     * @brief fieldmedia_keywords_
     * field media keyword -> field media index
     */
    std::unordered_map<QString, ifldmd::FieldMediaIndexType> fieldmedia_keywords_;

    /**
     * @brief fieldmedias
     * fieldmedias attached
     */
    std::unordered_map<ifldmd::FieldMediaIndexType, ifldmd::InstFieldMedia*> fieldmedias_;

    /**
     * @brief sensingmedia_locations_
     * smdid -> <fldmd id, smdtmpl key, usage type>
     */

    QReadWriteLock m_sensingmedia_acceleration_indexes_mutex;
    std::unordered_map<ifldmd::SensingMediaIdType,
                       std::tuple<ifldmd::FieldMediaIndexType, QString, ifldmd::WAVE_PTY_USAGE_TYPE>> sensingmedia_acceleration_indexes_;

    QReadWriteLock m_modpack_mutex;
    ifldmd::ModulationPack* modpack_ = nullptr;


private:

    /**
     * @brief stop_cond_
     * 停止条件，接触停止，爆炸停止等情况
     */
    QReadWriteLock m_stop_cond_mutex;
    InstagentStopCondition* stop_cond_ = nullptr;

private:

    /**
     * @brief ib_
     * 实体的情报板
     */
    QReadWriteLock m_ib_mutex;
    IntelligenceBoard* ib_;

private:
    QReadWriteLock m_asm_relations_mutex;
    QStringList asm_relation_keys_ordered_;

    /**
     * @brief asm_relations_
     * asmKey -> InstagentsRelation object
     */
    std::unordered_map<QString, InstagentsRelation*> asm_relations_;


private:


    /**
     *
     * 实体的状态池，这个状态池可以被脚本（Axn和OODA）直接访问到
     *
     */
    QReadWriteLock m_vardefs_mutex;
    InstagentVariableDefs* vardefs_;

    /**
     * @brief varpool_
     * 参数池，参数实例化和运行时数据存储区域
     */
    QReadWriteLock m_varpool_mutex;
    InstagentVariablePool* varpool_;


private:
    QReadWriteLock *m_axns_mutex;
    /**
     * @brief axn_ids_ordered_
     * 存储有序的axn的ID
     */
    QList<ScriptEngineIdType> axn_ids_ordered_;

    /**
     * @brief axns_
     * 动作脚本执行器
     */
    std::unordered_map<ScriptEngineIdType, InstagentAxnScript*> axns_;

    QReadWriteLock *m_oodas_mutex;
    /**
     * @brief axn_ids_ordered_
     * 存储有序的axn的ID
     */
    QList<ScriptEngineIdType> ooda_ids_ordered_;

    /**
     * @brief oodas_
     * OODA脚本执行器
     */
    std::unordered_map<ScriptEngineIdType, InstagentOODAScript*> oodas_;

#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    QReadWriteLock m_pStateEvaluatorSpaceManager_mutex;
    StateEvaluatorSpaceManager * m_pStateEvaluatorSpaceManager;

    QReadWriteLock m_pExprtkScriptFunctionPool_mutex;
    ExprtkScriptFunctionPool* m_pExprtkScriptFunctionPool;
#endif
private:

    QStringList btkeys_;
    QReadWriteLock m_bts_mutex;
    std::unordered_map<QString, iagnt::BehaviorTree*> bts_;

private:

    /**
     * @brief datafusioner_
     * 专用于数据融合的模块，对于navigate算法而言非常重要
     * navigate算法的目标数据除了直接从feedback_to_B接口获取以外，还可以从datafusioner处获取
     * datafusioner主要收集来自于：
     * 1. COMM方式订阅来的其他传感器发布来的数据（例如弹自己有传感器可以感知目标，但是同时接收预警机通过COMM发布的目标数据）
     * 2. 自身传感器感知得到的目标数据，例如弹体本身的红外传感器、雷达传感器、可见光传感器等返回的数据
     * 这些数据收集融合到DataFusioner中，最后融合得到目标数据
     */
    QReadWriteLock m_datafusioner_mutex;
    TargetDataFusionerBase* datafusioner_;

public:
    bool get_evaluator_double_val(const QString &statename,  double& getval);
    bool get_evaluator_string_val(const QString &statename,  std::string& getval);
#ifndef USING_DISABLE_EVALUATE_SCRIPT_BY_EXPRTK
    ExprtkScriptFunctionPool *exprtkScriptFunctionPool();
#endif

    CommStackReceiver *cmmstk_rcv() const;

    void set_lifespan_status(E_LIFESPAN_STATUS newLifespan_status);
    E_LIFESPAN_STATUS get_lifespan_status();
    void mark_destroyed_by_physical_hit(AgentIdType sourceAgentId);
    bool was_destroyed_by_physical_hit();
    AgentIdType physical_hit_source_agent_id();

private:

    template<class T_KEY,class T_VAL>
    T_VAL* element_or_null(const std::unordered_map<T_KEY, T_VAL*>& _hash_map_, const T_KEY & hashkey)
    {
        if (_hash_map_.find(hashkey) != _hash_map_.end())
        {
            return _hash_map_.at(hashkey);
        }
        return nullptr;
    }

    template<class T_KEY,class T_VAL, class PTR>
    T_VAL *element_by_keyword_or_null(const std::unordered_map<T_KEY, T_VAL*>& _hash_map_, PTR _Pred)
    {
        auto itor = std::find_if(_hash_map_.begin(),
                                 _hash_map_.end(),
                                 _Pred);
        if(itor != _hash_map_.end())
        {
            return itor->second;
        }
        return nullptr;
    }


    template<class T_KEY,class T_VAL>
    bool add_element(std::unordered_map<T_KEY, T_VAL*>& _hash_map_, QList<T_KEY>& _hash_ordered_, const T_KEY & hashkey, T_VAL *ele)
    {
        if (ele && _hash_map_.find(hashkey) == _hash_map_.end())
        {
            _hash_map_.insert(std::make_pair(hashkey, ele));
            _hash_ordered_.append(hashkey);
            return true;
        }
        return false;
    }

    template<class T_KEY,class T_VAL>
    bool remove_element(std::unordered_map<T_KEY, T_VAL*>& _hash_map_, QList<T_KEY>& _hash_ordered_, const T_KEY & hashkey)
    {
        auto itor = _hash_map_.find(hashkey);
        if (itor != _hash_map_.end())
        {
            auto &ele = itor->second;
            ele->deleteLater();
            ele = nullptr;
            _hash_map_.erase(itor);
            _hash_ordered_.removeAll(hashkey);
            return true;
        }
        return false;
    }

    template<class T_KEY,class T_VAL>
    void remove_all_element(std::unordered_map<T_KEY, T_VAL*>& _hash_map_, QList<T_KEY>& _hash_ordered_)
    {
        for (auto itor = _hash_map_.begin(); itor != _hash_map_.end(); itor++)
        {
            if(itor->second)
            {
                itor->second->deleteLater();
                itor->second = nullptr;
            }
        }
        _hash_map_.clear();
        _hash_ordered_.clear();
    }

private:
    QReadWriteLock m_wpps_mutex;
    /**
     * @brief wppkeys_ordered_
     * 路径包指纹列表
     */
    QStringList wppkeys_ordered_;

    /**
     * @brief wpps_
     */
    std::unordered_map<QString, InstagentWaypointPack*> wpps_;

    QReadWriteLock m_wpps_pattern_mutex;
    uint32_t waypointsIndexActive;
    QStringList wppkeys_ordered_pattern;
    std::unordered_map<QString, InstagentWaypointPack*> wpps_pattern;
private:
    QReadWriteLock m_pois_mutex;
    /**
     * @brief poikeys_ordered_
     * POI点指纹列表
     */
    QStringList poikeys_ordered_;

    /**
     * @brief pois_
     * 兴趣点列表
     * poiKey指纹 -> 兴趣点对象
     */
    std::unordered_map<QString, PointOfInterest*> pois_;

private:

    QReadWriteLock m_fences_mutex;
    /**
     * @brief fencekeys_ordered_
     * 约束围栏指纹列表
     */
    QStringList fencekeys_ordered_;

    /**
     * @brief fences_
     * 兴趣点列表
     * fenceKey指纹 -> 约束围栏对象
     */
    std::unordered_map<QString, ControlFence*> fences_;

private:

    QReadWriteLock m_tsmarks_mutex;
    /**
     * @brief fencekeys_ordered_
     * 时空标注指纹列表
     */
    QStringList tsmarkkeys_ordered_;

    /**
     * @brief tsmarks_
     * 时空标注列表
     * tsmarkKey指纹 -> 时空标注对象
     */
    std::unordered_map<QString, TimeSpaceMark*> tsmarks_;

private:

    QReadWriteLock m_rschedulers_mutex;
    /**
     * @brief rscheduler_keywords_ordered_
     * 资源分配器关键字排序
     */
    QStringList rscheduler_keywords_ordered_;

    /**
     * @brief rschedulers_
     * rscheduler keyword -> rscheduler
     */
    std::unordered_map<QString, ResourceSchedulerBase*> rschedulers_;


private:
    /**
     * @brief effects_
     * 更新当前实体上的fbb_event的刷新效果
     */
    QReadWriteLock m_effects_mutex;
    std::unordered_map<QPair<AgentIdType,ifldmd::SensingMediaIdType>, bool> effects_;

private:
    /**
     * @brief visitor_agent_registries_
     * 造访POI的Agent注册表
     * AgentId -> POI key
     */
    QReadWriteLock m_visitor_agent_registries_mutex;
    std::unordered_map<QString, QPair<QString, arma::vec4>> visitor_agent_registries_;


    QReadWriteLock m_event_record_mutex;
    std::unordered_map<TYPE_ULID, std::list<TYPE_ULID>> m_event_record;

    // Exact-range lifecycle for detection connections. H3 supplies coarse
    // candidates, while this set remembers which candidates have actually
    // crossed the configured radial boundary.
    QMutex m_exact_detection_connections_mutex;
    QSet<QString> m_exact_detection_connections;

    //std::unordered_map<EVENT_KEY_TYPE, UINT32> m_event_record;


    QMutex *m_p_instant_mutex;

    std::atomic_bool m_bResourceValid = false;

private:
    QReadWriteLock m_modsig_freqhoppings_mutex;
    QStringList modsig_freqhoppings_keywords_ordered_;
    std::unordered_map<QString, frqdst::FreqHoppingBase*> modsig_freqhoppings_;


    QReadWriteLock m_modsig_gaingraphs_mutex;
    QStringList  modsig_gaingraphs_keywords_ordered_;
    std::unordered_map<QString, ggph::GainGraphBase*> modsig_gaingraphs_;


    QReadWriteLock m_modsig_propagators_mutex;
    QStringList  modsig_propagators_keywords_ordered_;
    std::unordered_map<QString, ppgt::PropagatorBase*> modsig_propagators_;



private:

    /**
     * @brief cmmstk_rcv_
     */
    QReadWriteLock m_cmmstk_rcv_mutex;
    CommStackReceiver* cmmstk_rcv_ = nullptr;
private:

    QReadWriteLock m_working_status_mutex;
    E_LIFESPAN_STATUS m_lifespan_status;
    bool m_destroyed_by_physical_hit = false;
    AgentIdType m_physical_hit_source_agent_id = 0;

private:
    const QJsonObject * m_patterndataobj;
    UINT32 m_waypointsIndexActive;
    std::vector<std::tuple<QString,QJsonObject>> m_waypoints;

};

}



#endif // INSTAGENT_H
