#ifndef INSTAGENTPOOL_H
#define INSTAGENTPOOL_H

#include <QByteArray>
#include <QHash>
#include <QReadWriteLock>
#include <optional>
#include <set>
#include <InstagentGlobals.h>
#include "instagent_export_globals.h"

namespace iagnt {

class Instagent;



class INSTAGENT_EXPORT InstagentFormationsPool
{

public:
    enum E_AGENT_FORMATION_MOVE_TO_TYPE
    {
        E_AGENT_FORMATION_TYPE_MOVE_TO_NULL,
        E_AGENT_FORMATION_TYPE_MOVE_TO_NOCHANGE,
        E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NEW_FORMATION,
        E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NORMAL,
        E_AGENT_FORMATION_TYPE_MOVE_TO_FORMATION_NOT_EXIST
    };
    struct tagFormationMemberInfo
    {
        uint64_t agentId;
        double agentOffsetx;
        double agentOffsety;
        double agentOffsetz;
        bool isMainRoot;
        QString memberLevelPath;
        int32_t memberIndex;
    };
    struct tagFormationsItemInfo
    {
        QString m_formationSig;
        QString m_formationCode;
        QString m_formationName;
        QString m_formationNameI18n;
        int32_t m_formationPattern;
        QString m_formationPatternParams;
    };
    struct tagFormationsItem
    {
        tagFormationsItemInfo m_info;
        std::unordered_map<uint64_t,tagFormationMemberInfo> m_formationMembers;

        int32_t get_valid_member_index();
        void append_using_member_index(const int32_t& _memeber_index);
        void remove_using_member_index(const int32_t& _memeber_index);
        bool is_using_member_index(const int32_t& _memeber_index);
        std::set<int32_t> m_using_member_index;
    };

    static InstagentFormationsPool& instance();

    //初始化编队信息
    void init(std::unordered_map<QString,tagFormationsItem> &&_formations);

    //获取所有编队详细信息
    std::unordered_map<QString,tagFormationsItem> get_formations();

    //获取所有编队数量
    int32_t get_formations_size();

    //通过编队数量的序号获取 编队指纹
    std::optional<QString> get_formationsig_by_index(const int32_t & index);
    std::optional<QString> get_formationcode_by_index(const int32_t & index);

    //获取所有编队的指纹信息
    std::vector<QString> get_formations_sigs();
    std::vector<QString> get_formations_codes();


    //新增指定指纹的编队
    void append_formation(const QString& _formationSig,const QString& _formationCode);

    //新增指定指纹的编队
    void append_formation(tagFormationsItemInfo && _tagFormationInfo);

    //移除指定指纹的编队【将涉及到指定指纹的编队清理，将该编队旧有的实体添加到默认的未编排的的编队 "defalut_formation"】
    void remove_formation_bysig(const QString& _formationSig);
    void remove_formation_bycode(const QString& _formationCode);
    bool is_formation_exist_by_code(const QString& _formationCode);
    bool is_formation_exist_by_sig(const QString& _formationSig);

    std::optional<uint64_t> get_formation_mainroot_by_code(const QString& _formationCode);
    std::optional<uint64_t> get_formation_mainroot_by_sig(const QString& _formationSig);

    bool update_formation_mainroot_by_code(const QString& _formationCode, const uint64_t& agentid, bool bMainRoot = true);

    bool update_formation_mainroot_by_sig(const QString& _formationSig, const uint64_t& agentid, bool bMainRoot = true);

    //获取所有编队的信息
    std::vector<tagFormationsItemInfo> get_formations_info();

    std::optional<QString> get_formation_sig_by_code(const QString& _formationCode);
    //通过指定编队指纹获取指定编队信息
    std::optional<tagFormationsItemInfo> get_formation_info(const QString& _formationSig);

    //通过指定编队指纹获取指定编队信息【包括编队中所有实体信息】
    std::optional<tagFormationsItem> get_formation(const QString& _formationSig);

    //通过指定编队指纹获取归属于指定编队的实体agentid列表
    std::vector<uint64_t> get_formation_agents(const QString& _formationSig);



    ///////////////////////////////////////////////////////////////////////////////////////////////
    //通过指定agentid获取实体归属于的编的队信息
    std::optional<tagFormationsItemInfo> get_agent_formation_info(const uint64_t& agentid);

    std::optional<uint64_t> get_agent_formation_mainroot(const uint64_t& agentid);

    bool update_agent_formation_mainroot(const uint64_t& agentid,const uint64_t& new_mainagentid, bool bMainRoot = true);

    //通过指定agentid获取实体归属于的编队的信息【包括编队中所有实体信息】
    std::optional<tagFormationsItem> get_agent_formation(const uint64_t& agentid);

    //通过指定agentid获取该实体的的编队信息【包括编队中所有实体信息】
    std::optional<tagFormationMemberInfo> get_agent_formationmember_info(const uint64_t& agentid);

    //通过指定agentid获取实体归属于的编队的指纹信息
    std::optional<QString> get_agent_formation_info_formationSig(const uint64_t& agentid);
    std::optional<QString> get_agent_formation_info_formationCode(const uint64_t& agentid);

    //通过指定agentid获取实体归属于的编队的编队序号
    std::optional<int32_t> get_agent_formationmember_info_memberIndex(const uint64_t& agentid);

    //通过指定编队指纹更新指定编队信息
    bool update_formation_info(const QString& _formationSig, tagFormationsItemInfo && _tagFormationInfo);


    //通过指定实体agentid更新该实体的的编队信息
    bool update_agent_formationmember_info(const uint64_t& agentid, const tagFormationMemberInfo & _tagFormationMemberInfo);

    //通过指定编队指纹确认是否包含指定agentid的实体
    bool is_formation_contains_agent(const QString& _formationSig, const uint64_t& agentid);

    //将指定agentid的实体 移动到 指定指纹的编队中【将涉及到从指定agentid的实体当前归属于的编队中移除，再添加到指定指纹的编队中】
    E_AGENT_FORMATION_MOVE_TO_TYPE move_agent_to_formation(const uint64_t& agentid, const QString& _append_formationSig, bool benableautocreatefromation = true);

    //将指定agentid的实体 从指定指纹的编队中 移除 【将涉及到从指定agentid的实体当前归属于的编队中移除，再添加到默认的未编排的的编队 "defalut_formation"】
    void remove_agent_from_formation_to_cycle(const uint64_t& agentid, const QString& _remove_formationSig);

    //将指定agentid的实体 从指定指纹的编队中 移除 【返回该实体的的编队信息】
    std::optional<InstagentFormationsPool::tagFormationMemberInfo> remove_agent_from_formation(const uint64_t& agentid, const QString& _remove_formationSig);

    //指定编队指纹的编队添加实体信息
    E_AGENT_FORMATION_MOVE_TO_TYPE append_agent_to_formation(const QString& _append_formationSig, tagFormationMemberInfo&& _tagFormationMemberInfo, bool benableautocreatefromation = true);

private:
    InstagentFormationsPool() = default;
    ~InstagentFormationsPool() = default;
    InstagentFormationsPool(const InstagentFormationsPool&) = delete;
    InstagentFormationsPool& operator=(const InstagentFormationsPool&) = delete;

private:
    QReadWriteLock m_formations_mutex;
    std::unordered_map<QString,tagFormationsItem> m_formations;
    std::unordered_map<uint64_t,tagFormationsItem*> m_agent_formations;
};

class INSTAGENT_EXPORT InstagentPool {
public:
    static InstagentPool* instance();

    bool has_instagent_id(const AgentIdType& instagent_id);
    Instagent* instagnt_or_null(const AgentIdType& instagent_id);

    /**
     * @brief create_instagent
     * @param instagent_id, 可以为空字符串，如果是空的，将会让系统自动生成instagent_id
     * @return
     */
    Instagent* create_instagent(const AgentIdType& instagent_id);

    /**
     * @brief purge_instagent
     * 可以通过指定instagent_id回收实体
     * @param instagent_id
     */
    void purge_instagent(const AgentIdType& instagent_id);

    /**
     * @brief instagent_ids
     * get all the ids in list，池中实体数量不多的时候，可以通过这个API拿到所有的ids
     * @return
     */
    AgentIdTypes instagent_ids();

    /**
     * @brief instagent_size
     * get the instagent size
     * @return
     */
    int instagent_size();

    /**
     * @brief instagent_begin
     * if the agent size is too large, use the iterator to traverse
     * @return
     */
    QHash<AgentIdType, Instagent*>::iterator instagent_begin();

    /**
     * @brief instagent_begin
     * if the agent size is too large, use the iterator to traverse
     * @return
     */
    QHash<AgentIdType, Instagent*>::iterator instagent_end();

private:
    InstagentPool() = default;
    ~InstagentPool() = default;
    InstagentPool(const InstagentPool&) = delete;
    InstagentPool& operator=(const InstagentPool&) = delete;

private:
    /*
     * 实体的存储列表，申请实体的统一实例化资源池
     * agent id -> agent instance
     */

    static QReadWriteLock agents_mutex;
    static QHash<AgentIdType, Instagent*> agents_;

    /*
        实体列表的数据记录日志
        构造每个实体的实例化后的日志
        <inst id, <time stamping, log json>>
     */
    static QHash<AgentIdType, QHash<qint64, QString>> agents_logs_;
};

}   // namespace iwp

#endif   // INSTAGENTPOOL_H
