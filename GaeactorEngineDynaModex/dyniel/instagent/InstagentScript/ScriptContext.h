#ifndef SCRIPTCONTEXT_H
#define SCRIPTCONTEXT_H

#include "Instagent.h"
#include <QString>
#include <QHash>
#include "InstagentGlobals.h"

namespace iagnt {

enum  E_DYN_SHIFT_DEAL_MODE
{
    E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_DIRECT = 0,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_WPK_WITH_PREPARE_MODE,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_TAGENT_WPS,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_PREPARE_MODE,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS,
    E_DYN_SHIFT_DEAL_MODE_SHIFT_TARGET_WPS_WITH_CUR_POS_WITH_PREPARE_MODE,
};

enum  E_AGENT_GET_PARENT_MODE
{
    E_AGENT_GET_PARENT_MODE_CUR = 0,
    E_AGENT_GET_PARENT_MODE_PREV
};


enum  E_AGENT_GET_POSITION_MODE
{
    E_AGENT_GET_POSITION_MODE_CUR = 0,
    E_AGENT_GET_POSITION_MODE_PREV
};

enum  E_AGENT_GET_ATTITUDE_MODE
{
    E_AGENT_GET_ATTITUDE_MODE_CUR = 0,
    E_AGENT_GET_ATTITUDE_MODE_PREV
};


enum  E_DETACH_TO_DYN_SHIFT_MODE_PARAMS
{
    E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_ORDER = 0,
    E_DETACH_TO_DYN_SHIFT_MODE_PARAMS_IMMEDIATELY = 1,
};


enum  E_SCRIPT_BOOL_TYPE
{
    E_SCRIPT_BOOL_TYPE_FALSE = 0,
    E_SCRIPT_BOOL_TYPE_TRUE = 1,
};





#define AGENT_SMD_ADHUST_PCH ("pch")
#define  AGENT_SMD_ADHUST_AZM ("azm")
#define  AGENT_SMD_ADHUST_DPCH ("dpch")
#define  AGENT_SMD_ADHUST_DAZM ("dazm")
#define  AGENT_SMD_ADHUST_RADIUS ("radius")


#define  AGENT_MOVING_RESUME ("resume")
#define  AGENT_MOVING_PAUSE ("pause")

#define  COMM_SEND_WAYPOINTS ("waypoints")
#define  COMM_SEND_VARIABLES ("variables")
#define  COMM_SEND_DYNAMICS ("dynamics")
#define  COMM_SEND_ACTIONS ("actions")

#define  FORMATION_SIG ("formationsig")
#define  FORMATION_CODE ("formationcode")
#define  FORMATION_NAME ("formationname")
#define  FORMATION_NAMEI18N ("formationnamei8n")
#define  FORMATION_PATTERN ("formationpattern")
#define  FORMATION_PATTERNPARAMS ("formationpatternparams")

#define  FORMATION_MAINROOT ("mainroot")
#define  FORMATION_ISMAINROOT ("ismainroot")
#define  FORMATION_MEMBERINFO_AGENTOFFSETX ("agentoffsetx")
#define  FORMATION_MEMBERINFO_AGENTOFFSETY ("agentoffsety")
#define  FORMATION_MEMBERINFO_AGENTOFFSETZ ("agentoffsetz")
#define  FORMATION_MEMBERINFO_MEMBERINDEX ("memberindex")
#define  FORMATION_MEMBERINFO_MEMBERLEVELPATH ("memberlevelpath")


#define  FORMATION_GET_SIZE ("formationssize")
#define  FORMATION_ELEMENT_SIG ("formationselement_sig")
#define  FORMATION_ELEMENT_CODE ("formationselement_code")






class ScriptContext
{
public:
    ScriptContext();
    /**
     * @brief mimo_func_accessible_ctxid
     * 每一个函数都要多继承当前这个ScriptContext类
     * 这一个函数可访问的上下文ID在表达式求职器更新，初始化用户自定义函数时调用，保证在函数调用时可以访问到agent上下文
     * @return
     */

    Instagent* get_mimo_func_accessible_agent() const;
    void set_mimo_func_accessible_agent(Instagent* pInstagent);

//    static const QStringList engine_names(const quint64& ctxt_id);
//    static void init_context_content(const quint64& ctxt_id,
//                                     const QStringList &new_engine_names);

//    static QByteArray& frame_in_hex(const quint64& ctxt_id, const QString& engine_name);
//    static void update_frame_in_hex(const quint64 ctxt_id, const QString& engine_name, const QByteArray &new_frame_in_hex);



//    ScriptEngineIdType script_context_id() const;
//    void set_script_context_id(ScriptEngineIdType ctxt_id);
//    static bool has_script_context_id(ScriptEngineIdType ctxt_id);

private:

    Instagent* mimo_func_accessible_agent;

//private:

//    ScriptEngineIdType context_id_;

//    enum ContextEnumIndex {

//        ContextEnumIndexEngineName = 0,
//        ContextEnumIndexFrameCache = 1

//    };

//    // cache frame in hex bin
//    // script id -> engine name -> frame hex cache
//    static QHash<quint64, QHash<QString, QByteArray>> context_contents_;

//    static QByteArray frame_dummy_;
//    static QString engine_name_dummy_;

};

}


#endif // SCRIPTCONTEXT_H
