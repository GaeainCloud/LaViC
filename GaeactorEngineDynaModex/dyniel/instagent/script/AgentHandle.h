#ifndef AGENTHANDLE_H
#define AGENTHANDLE_H
#include <QObject>


#include "StateSpace.h"
#include "AgentSpaceManager.h"

#include "instagent_export_globals.h"
namespace iagnt {
    class Instagent;
    class InstagentScriptBase;
};
namespace VariablesSpace {

// 动态转换选项枚举，用于定义代理在动态变换时的不同方式
enum  E_DYN_SHIFT_OPTION : DATATYPE_UINTEGER_8
{
    E_DYN_SHIFT_OPTION_WPK_DIRECT = 0,                               // 直接使用航点包，不进行预处理
    E_DYN_SHIFT_OPTION_WPK_WITH_PREPARE_MODE,                        // 使用航点包并进入准备模式
    E_DYN_SHIFT_OPTION_TAGENT_WPS,                                   // 使用代理的航点系统
    E_DYN_SHIFT_OPTION_TARGET_WPS,                                   // 使用目标的航点系统
    E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_PREPARE_MODE,                 // 使用目标的航点系统并进入准备模式
    E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS,                      // 使用目标的航点系统和当前位置
    E_DYN_SHIFT_OPTION_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE,    // 使用目标的航点系统和当前位置并进入准备模式
};

// 获取模式枚举，用于指定获取当前或之前的数据
enum  E_GET_MODE : DATATYPE_UINTEGER_8
{
    E_MODE_CUR = 0,    // 获取当前数据
    E_MODE_PREV        // 获取先前数据
};

// 传感媒体控制选项枚举，定义对传感媒体的不同控制操作
enum  E_SMD_CTRL_OPTION : DATATYPE_UINTEGER_8
{
    E_SMD_CTRL_OPTION_UNKNOWN = 0,   // 未知操作
    E_SMD_CTRL_OPTION_RECYCLE,       // 回收传感媒体
    E_SMD_CTRL_OPTION_PAUSE,         // 暂停传感媒体
    E_SMD_CTRL_OPTION_RESUME,        // 恢复传感媒体
    E_SMD_CTRL_OPTION_OPEN,          // 打开传感媒体
    E_SMD_CTRL_OPTION_CLOSE          // 关闭传感媒体
};

// 解除附加到动态转换模式参数枚举，指定解除附加的方式
enum  E_DETACH_TO_DYN_SHIFT_MODE_PARAMS : DATATYPE_UINTEGER_8
{
    E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER = 0,       // 按顺序解除附加
    E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY = 1, // 立即解除附加
};

// 事件模式枚举，定义事件的不同操作类型
enum E_EVENT_MODE : DATATYPE_UINTEGER_8
{
    E_EVENT_MODE_NULL,     // 空事件模式
    E_EVENT_MODE_ADD,      // 添加事件
    E_EVENT_MODE_REMOVE,   // 移除事件
    E_EVENT_MODE_UPDATE,   // 更新事件
};

// 唯一标识符类型枚举，区分不同实体的唯一标识符
enum E_ULID_TYPE : DATATYPE_UINTEGER_8
{
    E_ULID_TYPE_AGENT,         // 代理的唯一标识符
    E_ULID_TYPE_SENSINGMEDIA,  // 传感媒体的唯一标识符
    E_ULID_TYPE_POI_SCENE,     // 场景兴趣点的唯一标识符
    E_ULID_TYPE_POI_AGENT,     // 代理兴趣点的唯一标识符
    E_ULID_TYPE_POI_SCENE_RES, // 场景兴趣点资源的唯一标识符
    E_ULID_TYPE_POI_AGENT_RES, // 代理兴趣点资源的唯一标识符
};

// 代理生命周期状态枚举，表示代理在其生命周期中的不同状态
enum E_AGENT_LIFESPAN : DATATYPE_UINTEGER_8
{
    E_AGENT_LIFESPAN_UNKNOWN = 0,                  // 未知状态
    E_AGENT_LIFESPAN_VALID = 1,                    // 有效状态
    E_AGENT_LIFESPAN_INVALID_STOP_STEP = 2,        // 无效状态-停止步进
    E_AGENT_LIFESPAN_INVALID_STOP_STEP_CLEAR_RES = 3, // 无效状态-停止步进并清除资源
    E_AGENT_LIFESPAN_INVALID = 4,                  // 无效状态
    E_AGENT_LIFESPAN_CLEAR_RES = 5,                // 清除资源状态
};

// 传感媒体工作模式枚举，定义传感媒体的不同工作状态
enum E_FMD_WKMD {
    E_FMD_WKMD____SLEEP___ = -999,  // 睡眠模式
    E_FMD_WKMD___SEARCH___ = 0,     // 搜索模式
    E_FMD_WKMD_COARSETRACK = 10,    // 粗略跟踪模式
    E_FMD_WKMD__FINETRACK_ = 11,    // 精细跟踪模式
    E_FMD_WKMD___LOSTPRC__ = 20,    // 丢失处理模式
    E_FMD_WKMD_REFLECTION_ = 999    // 反射模式
};

enum E_WAVE_PTY_USAGE_TYPE :DATATYPE_UINTEGER_8 {

    E_WAVE_PTY_USAGE_UNDEFINED = 0x00,
    E_WAVE_PTY_USAGE_ECHOSENSE = 0x01,
    E_WAVE_PTY_USAGE_INTFERNCE = 0x02,
    E_WAVE_PTY_USAGE_SUPRESSOR = 0x03,
    E_WAVE_PTY_USAGE_LASERBURN = 0x04,
    E_WAVE_PTY_USAGE_VIBRATION = 0x05,
    E_WAVE_PTY_USAGE_MCRWVBURN = 0x06,
    E_WAVE_PTY_USAGE_SHOCKWAVE = 0x07,
    E_WAVE_PTY_USAGE_DETECTION = 0x08,
    E_WAVE_PTY_USAGE_EXPLOSION = 0x09,
    E_WAVE_PTY_USAGE_SPACEOVLP = 0xFD,
    E_WAVE_PTY_USAGE___COMM___ = 0xFE,
    E_WAVE_PTY_USAGE__INFRARED = 0xFF

};

#define DECLARE_IMPLEMENT_DOUBLE_VARIABLE(varname,vartype,vardefaultval)\
public:\
    vartype m_##varname = vardefaultval;\
public:\
    void set_##varname(vartype newval) \
    {\
        m_##varname = newval;\
    };\
    vartype& get_##varname()\
    {\
        return m_##varname; \
    };

class EventVariables
{
public:
    EventVariables();
    ~EventVariables();
    EventVariables(const EventVariables& other);
    EventVariables(EventVariables&& other);
    EventVariables& operator=(const EventVariables& other);
    void reset();

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(alon, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(alat, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(ahgt, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(aref, DATATYPE_UINTEGER_8, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(asimtime, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(aid, DATATYPE_ID, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(abdist, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(usage, DATATYPE_UINTEGER_8, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(modsig, DATATYPE_ID, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(field, DATATYPE_ID, 0);

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(poi_key, DATATYPE_STRING, "");
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(bid, DATATYPE_ID, 0);

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(blon, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(blat, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(bhgt, DATATYPE_NUMERICAL, 0.0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(bref, DATATYPE_UINTEGER_8, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(bsimtime, DATATYPE_NUMERICAL, 0.0);

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(event_type, DATATYPE_UINTEGER_8, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(event_timestamp, DATATYPE_NUMERICAL, 0.0);

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(a_sensingid, DATATYPE_ID, 0);

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(self_id, DATATYPE_ID, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(self_iffcode, DATATYPE_STRING, "");
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(a_iffcode, DATATYPE_STRING, "");
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(b_iffcode, DATATYPE_STRING, "");

    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(sensorulidType, DATATYPE_UINTEGER_8, 0);
    DECLARE_IMPLEMENT_DOUBLE_VARIABLE(entityulidType, DATATYPE_UINTEGER_8, 0);

    std::string to_string() const;
    void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
};

class INSTAGENT_EXPORT AgentScript
{
public:
    AgentScript() {};
    ~AgentScript() {};
    // 脚本类型枚举，区分不同功能的脚本

    bool addChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,iagnt::ScriptEngineIdType _script_id,const std::string& scriptName, std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    bool removeChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const std::string& scriptName);
    bool removeChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const iagnt::ScriptEngineIdType& script_id);
    std::optional<std::shared_ptr<tagChaiInstance>> getChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const std::string& scriptName);
    std::optional<std::shared_ptr<tagChaiInstance>> getChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const iagnt::ScriptEngineIdType& script_id);
    bool hasChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const std::string& scriptName);
    bool hasChaiScript(tagChaiInstance::E_SCRIPT_TYPE _eScriptType,const iagnt::ScriptEngineIdType& script_id);
    bool updateChaiScriptExpression(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName, const std::string& script_Expression);
    bool updateChaiScriptExpression(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id, const std::string& script_Expression);
    bool updateChaiScriptActived(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const std::string& scriptName, bool _activated);
    bool updateChaiScriptActived(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, const iagnt::ScriptEngineIdType& script_id, bool _activated);

    void clearChaiScripts(tagChaiInstance::E_SCRIPT_TYPE _eScriptType);
    std::vector<iagnt::ScriptEngineIdType> listChaiScripts(tagChaiInstance::E_SCRIPT_TYPE _eScriptType, bool activated_only = false);
    std::shared_ptr<tagChaiInstance> createChaiScript(iagnt::AgentIdType _agent_id, iagnt::ScriptEngineIdType _script_id, const std::string& scriptName, const std::string& script_Expression, bool _activated, iagnt::InstagentScriptBase* pInstagentScriptBase, tagChaiInstance::E_SCRIPT_TYPE _eScriptType,bool bLoadFile = false);

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>>* getChais(tagChaiInstance::E_SCRIPT_TYPE _eScriptType);
    void reevaluate_callback(iagnt::ScriptEngineIdType _script_id, iagnt::InstagentScriptBase* m_pInstagentScriptBase);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    void initAgent(iagnt::Instagent* pAgent);

    void printf_actions(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    void printf_oodas(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    void printf_objects(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    void printf_funcs(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    void printf_all(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    bool engage(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
private:

    std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>> m_actionchais;
    std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>> m_oodachais;
    std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>> m_scenarioLifechais;
    std::unordered_map<iagnt::ScriptEngineIdType, std::shared_ptr<tagChaiInstance>> m_evaluatechais;

};
class INSTAGENT_EXPORT AgentHandle
{
public:
    // 构造函数
    AgentHandle();
    // 析构函数
    ~AgentHandle();

    // 获取代理的当前或先前位置
    DATATYPE_LOCATION position(const E_GET_MODE& getmode = E_MODE_CUR);
    // 获取代理的当前或先前姿态角
    DATATYPE_ATTITUDE attitude(const E_GET_MODE& getmode = E_MODE_CUR);
    // 获取代理的当前或先前速度
    DATATYPE_NUMERICAL speed(const E_GET_MODE& getmode = E_MODE_CUR);
    // 当前是否存在碰撞预警
    DATATYPE_BOOL collision_warning_valid();
    // 获取碰撞预警距离(米)，无预警时返回-1
    DATATYPE_NUMERICAL collision_warning_distance();
    // 获取碰撞预警方向角(度，北为0顺时针)
    DATATYPE_NUMERICAL collision_warning_azimuth();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 获取父代理的ID
    DATATYPE_ID parent(const E_GET_MODE& getmode = E_MODE_CUR);
    // 获取所有子代理的ID列表
    DATATYPE_IDS children();
    // 获取代理的生命周期状态
    E_AGENT_LIFESPAN lifespan_status();
    // 设置代理的生命周期状态
    bool set_lifespan_status(E_AGENT_LIFESPAN e_lifespan);
    // 记录物理命中来源并以可回收终态销毁代理。
    bool destroy_by_physical_hit(const DATATYPE_ID& sourceAgentId);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 将当前代理附加到另一个代理上，可以作为父代理或子代理
    bool attach(const DATATYPE_ID& otherAgentId, bool isAsParent = false);
    // 从当前附加的代理上分离，可以指定动态关键字和航点包关键字
    bool detach(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_ID& otherAgentId = 0xFF,bool bAppendTargetToWaypoint = false);
    // 将所有子代理移动并附加到其他代理上
    bool move_children_attach_to_other(const DATATYPE_ID& otherAgentId);
    // 将代理从当前位置分离到指定位置
    bool detach_to_location(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const DATATYPE_LOCATION& location, const DATATYPE_ID& otherAgentId = 0xFF);
    // 动态转换代理的飞行模式，可以指定不同的转换选项
    bool dyn_shift(const DATATYPE_STRING& dyn_keyword, const DATATYPE_STRING& wpk_keyword, const E_DYN_SHIFT_OPTION& dyn_shift_option = E_DYN_SHIFT_OPTION_WPK_DIRECT);
    // 切换代理的动态模式，可以传递数值参数列表
    bool shift_mode(const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode,const DATATYPE_NUMERICALS& params= DATATYPE_NUMERICALS(), bool immediately = false);
    // 切换代理的动态模式，可以传递字符串参数
    bool shift_mode(const DATATYPE_STRING& dyn_keyword, const DATATYPE_INTEGER& dyn_mode, const DATATYPE_STRING& params);
    // 获取当前或指定动态关键字的动态模式
    DATATYPE_INTEGER dyn_mode(const DATATYPE_STRING& dyn_keyword="");
    // 延迟触发代理动作
    bool trigger_action(const DATATYPE_STRING& action_keyword, const DATATYPE_ID& delay_time_out_ms = 0);
    // 延迟触发代理速度变化
    bool trigger_speed(const DATATYPE_NUMERICAL& speed, const DATATYPE_ID& delay_time_out_ms = 0);
    bool trigger_speed(const DATATYPE_ID& agentid, const DATATYPE_ID& sensingmediaid, const DATATYPE_NUMERICAL& speed, const E_EVENT_MODE& eventmode, const DATATYPE_ID& delay_time_out_ms = 0);
    // 导航代理到指定位置
    bool navigating(const DATATYPE_LOCATION& location);
    // 检查代理是否正在导航中
    bool is_navigating();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 通过字段键和模型信号创建传感媒体
    DATATYPE_ID smd_create_by(const DATATYPE_STRING& fldkey,const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode);
    // 通过模板创建传感媒体
    DATATYPE_ID smd_create_by_tmpl(const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const E_FMD_WKMD& newworkingmode);
    // 通过模板创建传感媒体并设置工作模式
    DATATYPE_ID smd_create_by_tmpl_set_mode(const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode);
    // 通过模板创建传感媒体并设置工作模式(扩展功能)
    DATATYPE_ID smd_create_by_tmpl_set_mode_ex(const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const E_FMD_WKMD& oldworkingmode, const E_FMD_WKMD& newworkingmode);
    // 检查是否包含由模板创建的传感媒体
    bool is_contain_smd_create_by_tmpl(const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const E_FMD_WKMD& newworkingmode);
    // 对传感媒体位置进行操作
    bool smd_operate_position(const DATATYPE_ID& modsig, const DATATYPE_LOCATION& location,const DATATYPE_NUMERICAL &dis, const E_FMD_WKMD& newworkingmode);
    // 设置感知域半径
    bool smd_set_radius(const DATATYPE_STRING& fldkey_, const DATATYPE_ID& tmplmodsig_, const DATATYPE_NUMERICAL& radius);
    // 控制传感媒体的状态(回收、暂停、恢复等)
    bool smd_ctrl(const DATATYPE_ID& modsig, E_SMD_CTRL_OPTION option);
    // 检查指定的传感媒体是否存在
    bool is_smd_exist(const DATATYPE_ID& modsig);
    // 对传感媒体方向进行操作
    bool smd_operate_orient(const DATATYPE_ID& modsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode);
    // 按字段和模板设置传感媒体方向（运行时媒体 ID 可为动态值）
    bool smd_field_tmpl_operate_orient(const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ATTITUDE& attitude, const E_FMD_WKMD& newworkingmode);
    // 更新传感媒体的工作模式
    bool smd_update_workingmode(const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////    
    // 在指定字段中通过模板创建传感媒体
    DATATYPE_ID smd_field_tmpl_create(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ID& modsig, const E_FMD_WKMD& newworkingmode);
    // 对字段中的传感媒体位置进行操作
    bool smd_field_tmpl_operate_position(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_LOCATION& location, const DATATYPE_NUMERICAL& dis, const E_FMD_WKMD& newworkingmode, const DATATYPE_ID& modsig = 0);
    // 回收字段中的传感媒体
    bool smd_field_tmpl_recycle(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ID& modsig);
    // 检查字段中是否存在指定的传感媒体
    bool is_smd_field_tmpl_exist(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& fldkey, const DATATYPE_ID& tmplmodsig, const DATATYPE_ID& modsig);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // 向其他代理发送字符串类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_STRING& param);
    // 向其他代理发送无符号整数类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_ID& param);
    // 向其他代理发送数值类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_NUMERICAL& param);
    // 向其他代理发送位置类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_POSITION& param);
    // 向其他代理发送地理位置类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_LOCATION& param);
    // 向其他代理发送航点类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_WAYPOINT& param);
    // 向其他代理发送航点列表类型的通信消息
    bool comm_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& topic_, const DATATYPE_STRING& subtopic_, const DATATYPE_WAYPOINTS& param);
    // 创建或更新与其他代理的联系
    bool comm_upsert_contact(const DATATYPE_ID& otherAgentId);
    // 通过通信栈发送消息到其他代理
    bool commstack_send(const DATATYPE_ID& otherAgentId, const DATATYPE_STRING& commStackUsage, const DATATYPE_STRING& engineKeyedName, const DATATYPE_STRING& frameTxt);
    bool commstack_send(const DATATYPE_STRING& otherAgentId, const DATATYPE_STRING& commStackUsage, const DATATYPE_STRING& engineKeyedName, const DATATYPE_STRING& frameTxt);
    // 发送自定义消息帧
    bool dispatch_custom_msg_frame(const DATATYPE_ID& messagecode, const DATATYPE_ID mode, const DATATYPE_STRINGS& param_names, const DATATYPE_NUMERICALS& param_values = DATATYPE_NUMERICALS());
    // 将代理信息转换为字符串
    std::string to_string() const;
    // 打印代理信息
    void printf(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;

    // 打印代理变量信息
    void printf_variables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印代理动作变量信息
    void printf_actionvariables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印代理动态信息
    void printf_dynimcs(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印兴趣点信息
    void printf_pois(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印传感媒体信息
    void printf_smds(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印通信信息
    void printf_comms(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印航点包信息
    void printf_waypoints(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印目标信息
    void printf_targets(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;

    void printf_neighbors(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    // 打印事件变量信息
    void printf_eventvariables(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;

    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 清除所有变量
    void clearVariables();
    // 清除所有动作变量
    void clearActionsVariables();
    // 清除指定名称的动作变量
    void clearActionsVariables(const std::string& actionname);
    // 重置代理状态
    void reset();
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 向ChaiScript解释器注册代理功能
    void registerChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    void registerEvaluateChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册变量相关功能
    void registerVariablesChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    void registerVariablesToChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // 注册数据类型到ChaiScript解释器
    static void registerDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

    // 初始化代理
    void initAgent(iagnt::Instagent* pAgent);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define DECLARE_IMPLEMENT_DTO(vartype)\
    static void parse_string_to_object(const QString& valstr, vartype& obj);\
    static void parse_string_to_object_ex(const std::string& valstr, vartype& obj);\
    static std::string parse_object_to_string(const vartype& obj);
    /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    // 下面是各种数据类型的字符串解析和转换函数
    DECLARE_IMPLEMENT_DTO(DATATYPE_BOOL);
    DECLARE_IMPLEMENT_DTO(DATATYPE_CHAR);
    DECLARE_IMPLEMENT_DTO(DATATYPE_INTEGER_8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_INTEGER_16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_INTEGER_32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_UINTEGER_8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_UINTEGER_16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_UINTEGER_32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_INTEGER);
    DECLARE_IMPLEMENT_DTO(DATATYPE_ID);
    DECLARE_IMPLEMENT_DTO(DATATYPE_NUMERICAL);
    DECLARE_IMPLEMENT_DTO(DATATYPE_STRING);
    DECLARE_IMPLEMENT_DTO(DATATYPE_POSITION);
    DECLARE_IMPLEMENT_DTO(DATATYPE_LOCATION);
    DECLARE_IMPLEMENT_DTO(DATATYPE_ATTITUDE);
    DECLARE_IMPLEMENT_DTO(DATATYPE_WAYPOINT);

    // 下面是各种数据类型数组的字符串解析和转换函数
    DECLARE_IMPLEMENT_DTO(DATATYPE_BOOLS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_CHARS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_BYTES);
    DECLARE_IMPLEMENT_DTO(DATATYPE_NUMERICALS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_INTEGERS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_IDS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_STRINGS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_POSITIONS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_LOCATIONS);
    DECLARE_IMPLEMENT_DTO(DATATYPE_ATTITUDES);
    DECLARE_IMPLEMENT_DTO(DATATYPE_WAYPOINTS);

    // 下面是字符串映射到各种数据类型的字符串解析和转换函数
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2b);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2C);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2S);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2I8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2I16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2I32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2I64);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2U8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2U16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2U32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2ID);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2N);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2P);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2L);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2A);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_S2W);

    // 下面是整数映射到各种数据类型的字符串解析和转换函数
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2b);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2C);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2S);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2I8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2I16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2I32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2I64);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2U8);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2U16);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2U32);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2ID);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2N);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2P);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2L);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2A);
    DECLARE_IMPLEMENT_DTO(DATATYPE_MAP_I2W);
   
private:
    void targets_update();
    DATATYPE_IDS get_targets();
    bool targets_append_handler(const DATATYPE_STRING& targetagentidStr,const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid);
    bool targets_remove_handler(const DATATYPE_ID& targetagentid, const DATATYPE_ID& followhandleagentid);
    bool targets_clear_handler(const DATATYPE_ID& targetagentid);
    DATATYPE_IDS targets_handlers(const DATATYPE_ID& targetagentid);
    DATATYPE_LOCATION targets_location(const DATATYPE_ID& targetagentid);
    bool targets_clear();
    void neighbors_update();
    DATATYPE_IDS get_neighbors();

private:
    // 向ChaiScript解释器注册枚举数据类型
    static void registerEnumDataTypeChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册代理函数
    static void registerAgentFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册代理函数
    static void registerDtoFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册代理变量
    static void registerAgentVariablesChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册代理函数
    static void registerProtocFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    static void registerFormationFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);
    // 向ChaiScript解释器注册数学函数
    static void registerMathFuncChaiScript(std::shared_ptr<tagChaiInstance> pChaiScriptInstance);

    // 初始化动作变量
    void init_axn_variables();

    // 初始化自定义变量
    void init_custom_variables();
    // 初始化任务路径
    void init_waypointpackes();
    // 初始化兴趣点变量
    void init_poi_variables();

    bool append_utils_forward_val_from_varpool(std::vector<std::tuple<uint32_t, std::string, std::string> >& vals, const std::string& var_name, const std::string& varname, const std::string& varnameI18n);
public:
    void append_var_update_callback_func_list(StateSpace::variables_update_trigger_callback _var_update_trigger_callback);
    void remove_var_update_callback_func_list(StateSpace::variables_update_trigger_callback _var_update_trigger_callback);
private:

    void trigger_var_update_callback(const QString& var_name);
    void trigger_ui_access_update(const QString& var_name);
    void trigger_ui_access_period();
private:

    DATATYPE_MAP_S2STATE m_Variables;    
    DATATYPE_MAP_S2MSTATE m_ActionsVariables;
    DATATYPE_MAP_S2STATE m_Dynimcs;
    DATATYPE_MAP_S2MSTATE m_Pois;
    DATATYPE_MAP_S2STATE m_Smds;
    DATATYPE_MAP_S2STATE m_Comms;
    DATATYPE_MAP_S2STATE m_Waypointpacks;
    DATATYPE_MAP_ID2I2S m_Targets;
    DATATYPE_MAP_I2ID m_Neighbors;

    QReadWriteLock m_var_update_callback_func_list_mutex;
    std::list<StateSpace::variables_update_trigger_callback> m_var_update_callback_func_list;
public:

    VariablesSpace::AgentSpaceManager m_AgentSpaceManager;
    EventVariables m_Event;
    ////////////////////////////////////////////////////////////////////////////////////////////
    iagnt::Instagent* m_pAgent;
    bool m_prepared = false;
};


class INSTAGENT_EXPORT AgentHandleProcessor
{
public:
    AgentHandleProcessor();
    ~AgentHandleProcessor();

    void initAgent(iagnt::Instagent* pAgent);
    void initScenariolife();
    //void initEvaluate();
    void printfScriptInfo(std::shared_ptr<tagChaiInstance> pChaiScriptInstance) const;
    std::shared_ptr<VariablesSpace::AgentScript> get_pAgentScript();
    std::shared_ptr<VariablesSpace::AgentHandle> get_pAgentHandle();

    VariablesSpace::AgentSpaceManager* get_AgentSpaceManager();
    DATATYPE_ID get_agent_id();
private:
    std::shared_ptr<VariablesSpace::AgentScript > m_AgentScript;
    std::shared_ptr<VariablesSpace::AgentHandle> m_pAgentHandle;
};


class INSTAGENT_EXPORT AgentHandleProcessorPool
{
public:
    typedef std::function<void(const int32_t&, const uint64_t&, std::vector<std::tuple<uint32_t, std::string, std::string> >&&)> until_forward_custom_msgframe_callback;
    static AgentHandleProcessorPool& instance();
    virtual ~AgentHandleProcessorPool();

    void appendAgentHandleProcessor(std::shared_ptr<VariablesSpace::AgentHandleProcessor> agentHandleProcessor);
    void removeAgentHandleProcessor(DATATYPE_ID agentid);

    std::shared_ptr<VariablesSpace::AgentHandle> get_pAgentHandle(DATATYPE_ID agentid);

    void script_trace_print(const std::string& str, const tagChaiInstance* ptagChaiInstance, bool bNewLine = true);

    void script_trace_error(const tagChaiInstance* ptagChaiInstance, iagnt::AgentIdType m_agent_id,const std::string& str, bool bOk = true);

    void set_dispatch_custom_msgframe_callback(until_forward_custom_msgframe_callback _dispatch_custom_msgframe_callback);

    void set_until_forward_custom_msgframe(int32_t bEnable);
    int32_t get_until_forward_custom_msgframe();

private:
    AgentHandleProcessorPool() = default;
    AgentHandleProcessorPool(const AgentHandleProcessorPool&) = delete;
    AgentHandleProcessorPool& operator=(const AgentHandleProcessorPool&) = delete;
private:
    QReadWriteLock m_AgentHandleProcessors_mutex;
    std::unordered_map<DATATYPE_ID, std::shared_ptr<VariablesSpace::AgentHandleProcessor>> m_AgentHandleProcessors;

    until_forward_custom_msgframe_callback m_until_forward_custom_msgframe_callback = nullptr;

    int32_t m_until_forward_custom_msgframe_mode = 0xFF;
};
}
#endif // STATEEVALUATORSPACE_H
