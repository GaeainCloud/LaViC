#include "InstagentPool.h"
#include "Instagent.h"
#include "GengineCommon.h"

QReadWriteLock iagnt::InstagentPool::agents_mutex;
QHash<iagnt::AgentIdType, iagnt::Instagent*> iagnt::InstagentPool::agents_;

namespace iagnt {

InstagentPool* InstagentPool::instance() {
    static InstagentPool* instance = new InstagentPool;
    return instance;
}

bool InstagentPool::has_instagent_id(const AgentIdType &instagent_id)
{
    QReadLocker locker(&agents_mutex);
    return this->agents_.contains(instagent_id);
}

Instagent *InstagentPool::instagnt_or_null(const AgentIdType &instagent_id)
{
    if (has_instagent_id(instagent_id))
    {
        QReadLocker locker(&agents_mutex);
        return this->agents_[instagent_id];
    } else {
        return nullptr;
    }
}

Instagent *InstagentPool::create_instagent(const AgentIdType &instagent_id)
{
    if (has_instagent_id(instagent_id)) {
        return instagnt_or_null(instagent_id);
    }
    auto instagent_id0 = instagent_id;
    Instagent * instagent = new iagnt::Instagent();
    instagent->______update_instagent_id______(instagent_id0);
    {
        QWriteLocker locker(&agents_mutex);
        this->agents_.insert(instagent_id0, instagent);
    }
    return instagent;
}

void InstagentPool::purge_instagent(const AgentIdType &instagent_id)
{
    if (has_instagent_id(instagent_id)) {
        QWriteLocker locker(&agents_mutex);
        this->agents_.value(instagent_id)->deleteLater();
        this->agents_.remove(instagent_id);
    }
}

AgentIdTypes InstagentPool::instagent_ids()
{
    QReadLocker locker(&agents_mutex);
    return this->agents_.keys();
}

int InstagentPool::instagent_size()
{
    QReadLocker locker(&agents_mutex);
    return this->agents_.size();
}

QHash<AgentIdType, Instagent*>::iterator InstagentPool::instagent_begin()
{
    return this->agents_.begin();
}

QHash<AgentIdType, Instagent*>::iterator InstagentPool::instagent_end()
{
    return this->agents_.end();
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
InstagentFormationsPool &InstagentFormationsPool::instance()
{
    static InstagentFormationsPool instance;
    return instance;
}

void InstagentFormationsPool::init(std::unordered_map<QString, tagFormationsItem> &&_formations)
{
    QWriteLocker locker(&m_formations_mutex);
    m_formations = std::move(_formations);

    m_agent_formations.clear();
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        tagFormationsItem* ptagFormationsItem = &itor->second;
        const std::unordered_map<uint64_t,tagFormationMemberInfo> &_formationMembers = itor->second.m_formationMembers;
        for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
        {
            ptagFormationsItem->append_using_member_index(jitor->second.memberIndex);
            auto _agent_formations_itor = m_agent_formations.find(jitor->first);
            if(_agent_formations_itor == m_agent_formations.end())
            {
                m_agent_formations.insert(std::make_pair(jitor->first, ptagFormationsItem));
            }
            else
            {
                _agent_formations_itor->second = ptagFormationsItem;
            }
        }
    }
}

std::unordered_map<QString, iagnt::InstagentFormationsPool::tagFormationsItem> iagnt::InstagentFormationsPool::get_formations()
{
    QReadLocker locker(&m_formations_mutex);
    return m_formations;
}

int32_t InstagentFormationsPool::get_formations_size()
{
    QReadLocker locker(&m_formations_mutex);
    return m_formations.size();
}

std::optional<QString> InstagentFormationsPool::get_formationsig_by_index(const int32_t &index)
{
    QReadLocker locker(&m_formations_mutex);
    int32_t _index = 0;
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        if(_index == index)
        {
            return itor->second.m_info.m_formationSig;
        }
        _index++;
    }
    return std::nullopt;
}

std::optional<QString> iagnt::InstagentFormationsPool::get_formationcode_by_index(const int32_t &index)
{
    QReadLocker locker(&m_formations_mutex);
    int32_t _index = 0;
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        if(_index == index)
        {
            return itor->second.m_info.m_formationCode;
        }
        _index++;
    }
    return std::nullopt;
}

std::vector<QString> InstagentFormationsPool::get_formations_sigs()
{
    QReadLocker locker(&m_formations_mutex);
    std::vector<QString>  ret;
    ret.reserve(m_formations.size());
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        ret.push_back(itor->second.m_info.m_formationSig);
    }
    return ret;
}

std::vector<QString> InstagentFormationsPool::get_formations_codes()
{
    QReadLocker locker(&m_formations_mutex);
    std::vector<QString>  ret;
    ret.reserve(m_formations.size());
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        ret.push_back(itor->second.m_info.m_formationCode);
    }
    return ret;
}

std::vector<InstagentFormationsPool::tagFormationsItemInfo> InstagentFormationsPool::get_formations_info()
{
    QReadLocker locker(&m_formations_mutex);
    std::vector<InstagentFormationsPool::tagFormationsItemInfo>  ret;
    ret.reserve(m_formations.size());
    for(auto itor = m_formations.begin(); itor != m_formations.end(); itor++)
    {
        ret.push_back(itor->second.m_info);
    }
    return ret;
}

std::optional<QString> InstagentFormationsPool::get_formation_sig_by_code(const QString &_formationCode)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = std::find_if(m_formations.begin(),
                             m_formations.end(),[&](const std::unordered_map<QString,tagFormationsItem>::value_type &vt){
                                 return vt.second.m_info.m_formationCode == _formationCode;
                             });
    if(itor != m_formations.end())
    {
        return itor->first;
    }
    return std::nullopt;
}


bool InstagentFormationsPool::is_formation_exist_by_code(const QString &_formationCode)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = std::find_if(m_formations.begin(),
                             m_formations.end(),[&](const std::unordered_map<QString,tagFormationsItem>::value_type &vt){
                                 return vt.second.m_info.m_formationCode == _formationCode;
                             });
    if(itor != m_formations.end())
    {
        return true;
    }
    return false;
}

bool InstagentFormationsPool::is_formation_exist_by_sig(const QString &_formationSig)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        return true;
    }
    return false;
}


std::optional<uint64_t> InstagentFormationsPool::get_formation_mainroot_by_code(const QString& _formationCode)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = std::find_if(m_formations.begin(),
                             m_formations.end(),[&](const std::unordered_map<QString,tagFormationsItem>::value_type &vt){
                                 return vt.second.m_info.m_formationCode == _formationCode;
                             });
    if(itor != m_formations.end())
    {
        auto _formationMembers_itor = std::find_if(itor->second.m_formationMembers.begin(),
                                                   itor->second.m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                                       return vt.second.isMainRoot;
                                                   });
        if(_formationMembers_itor != itor->second.m_formationMembers.end())
        {
            return _formationMembers_itor->first;
        }
    }
    return std::nullopt;
}
std::optional<uint64_t> InstagentFormationsPool::get_formation_mainroot_by_sig(const QString& _formationSig)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        auto _formationMembers_itor = std::find_if(itor->second.m_formationMembers.begin(),
                                 itor->second.m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                     return vt.second.isMainRoot;
                                 });
        if(_formationMembers_itor != itor->second.m_formationMembers.end())
        {
            return _formationMembers_itor->first;
        }
    }
    return std::nullopt;
}

bool InstagentFormationsPool::update_formation_mainroot_by_code(const QString &_formationCode, const uint64_t &agentid, bool bMainRoot)
{
    QWriteLocker locker(&m_formations_mutex);
    auto itor = std::find_if(m_formations.begin(),
                             m_formations.end(),[&](const std::unordered_map<QString,tagFormationsItem>::value_type &vt){
                                 return vt.second.m_info.m_formationCode == _formationCode;
                             });
    if(itor != m_formations.end())
    {
        if(bMainRoot)
        {
            auto old_formationMembers_itor = std::find_if(itor->second.m_formationMembers.begin(),
                                                          itor->second.m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                                              return vt.second.isMainRoot;
                                                          });
            if(old_formationMembers_itor != itor->second.m_formationMembers.end())
            {
                if(agentid == old_formationMembers_itor->first)
                {
                    return true;
                }
                else
                {
                    old_formationMembers_itor->second.isMainRoot = false;
                }
            }
        }
        auto new_formationMembers_itor = itor->second.m_formationMembers.find(agentid);
        if(new_formationMembers_itor != itor->second.m_formationMembers.end())
        {
            new_formationMembers_itor->second.isMainRoot = bMainRoot;
        }
        else
        {
            return false;
        }
    }
    return true;
}

bool InstagentFormationsPool::update_formation_mainroot_by_sig(const QString &_formationSig, const uint64_t &agentid, bool bMainRoot)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        if(bMainRoot)
        {
            auto old_formationMembers_itor = std::find_if(itor->second.m_formationMembers.begin(),
                                                          itor->second.m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                                              return vt.second.isMainRoot;
                                                          });
            if(old_formationMembers_itor != itor->second.m_formationMembers.end())
            {
                if(agentid == old_formationMembers_itor->first)
                {
                    return true;
                }
                else
                {
                    old_formationMembers_itor->second.isMainRoot = false;
                }
            }
        }
        auto new_formationMembers_itor = itor->second.m_formationMembers.find(agentid);
        if(new_formationMembers_itor != itor->second.m_formationMembers.end())
        {
            new_formationMembers_itor->second.isMainRoot = bMainRoot;
        }
        else
        {
            return false;
        }
    }
    return true;
}


std::optional<InstagentFormationsPool::tagFormationsItemInfo> InstagentFormationsPool::get_formation_info(const QString& _formationSig)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        return itor->second.m_info;
    }
    return std::nullopt;
}

std::optional<iagnt::InstagentFormationsPool::tagFormationsItem> iagnt::InstagentFormationsPool::get_formation(const QString &_formationSig)
{
    QReadLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        return itor->second;
    }
    return std::nullopt;
}


std::vector<uint64_t> InstagentFormationsPool::get_formation_agents(const QString& _formationSig)
{
    QReadLocker locker(&m_formations_mutex);
    std::vector<uint64_t> ret;
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        const std::unordered_map<uint64_t,tagFormationMemberInfo> &_formationMembers = itor->second.m_formationMembers;
        ret.reserve(_formationMembers.size());
        for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
        {
            ret.push_back(jitor->first);
        }
    }
    return ret;
}


std::optional<InstagentFormationsPool::tagFormationMemberInfo> InstagentFormationsPool::get_agent_formationmember_info(const uint64_t& agentid)
{
    QReadLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        if(_agent_formations_itor->second)
        {
            return _agent_formations_itor->second->m_formationMembers.at(agentid);
        }
    }
    return std::nullopt;
}

std::optional<QString> InstagentFormationsPool::get_agent_formation_info_formationSig(const uint64_t& agentid)
{
    auto val = get_agent_formation_info(agentid);
    if(val.has_value())
    {
        return val.value().m_formationSig;
    }
    return std::nullopt;
}

std::optional<QString> InstagentFormationsPool::get_agent_formation_info_formationCode(const uint64_t &agentid)
{
    auto val = get_agent_formation_info(agentid);
    if(val.has_value())
    {
        return val.value().m_formationCode;
    }
    return std::nullopt;
}

std::optional<int32_t> InstagentFormationsPool::get_agent_formationmember_info_memberIndex(const uint64_t &agentid)
{
    auto val = get_agent_formationmember_info(agentid);
    if(val.has_value())
    {
        return val.value().memberIndex;
    }
    return std::nullopt;
}

std::optional<InstagentFormationsPool::tagFormationsItemInfo> InstagentFormationsPool::get_agent_formation_info(const uint64_t &agentid)
{
    QReadLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        if(_agent_formations_itor->second)
        {
            return _agent_formations_itor->second->m_info;
        }
    }
    return std::nullopt;
}

std::optional<uint64_t> InstagentFormationsPool::get_agent_formation_mainroot(const uint64_t &agentid)
{
    QReadLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        if(_agent_formations_itor->second)
        {
            auto itor = std::find_if(_agent_formations_itor->second->m_formationMembers.begin(),
                                     _agent_formations_itor->second->m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                         return vt.second.isMainRoot;
                                     });
            if(itor != _agent_formations_itor->second->m_formationMembers.end())
            {
                return itor->first;
            }
        }
    }
    return std::nullopt;
}

bool InstagentFormationsPool::update_agent_formation_mainroot(const uint64_t &agentid, const uint64_t &new_mainagentid, bool bMainRoot)
{
    QWriteLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        if(_agent_formations_itor->second)
        {
            if(bMainRoot)
            {
                auto old_formationMembers_itor = std::find_if(_agent_formations_itor->second->m_formationMembers.begin(),
                                                              _agent_formations_itor->second->m_formationMembers.end(),[&](const std::unordered_map<uint64_t,tagFormationMemberInfo>::value_type &vt){
                                                                  return vt.second.isMainRoot;
                                                              });
                if(old_formationMembers_itor != _agent_formations_itor->second->m_formationMembers.end())
                {
                    if(agentid == old_formationMembers_itor->first)
                    {
                        return true;
                    }
                    else
                    {
                        old_formationMembers_itor->second.isMainRoot = false;
                    }
                }
            }
            auto new_formationMembers_itor = _agent_formations_itor->second->m_formationMembers.find(agentid);
            if(new_formationMembers_itor != _agent_formations_itor->second->m_formationMembers.end())
            {
                new_formationMembers_itor->second.isMainRoot = bMainRoot;
            }
            else
            {
                return false;
            }
        }
    }
    return true;
}

std::optional<iagnt::InstagentFormationsPool::tagFormationsItem> iagnt::InstagentFormationsPool::get_agent_formation(const uint64_t &agentid)
{
    QReadLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        if(_agent_formations_itor->second)
        {
            return *_agent_formations_itor->second;
        }
    }
    return std::nullopt;
}

bool InstagentFormationsPool::update_formation_info(const QString& _formationSig, tagFormationsItemInfo && _tagFormationInfo)
{
    QWriteLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        itor->second.m_info = std::move(_tagFormationInfo);
        return true;
    }
    return false;
}

bool InstagentFormationsPool::update_agent_formationmember_info(const uint64_t& agentid, const tagFormationMemberInfo & _tagFormationMemberInfo)
{
    QWriteLocker locker(&m_formations_mutex);
    auto _agent_formations_itor = m_agent_formations.find(agentid);
    if(_agent_formations_itor != m_agent_formations.end())
    {
        tagFormationsItem* ptagFormationsItem = _agent_formations_itor->second;
        if(ptagFormationsItem)
        {
            auto &new_memberIndex = _tagFormationMemberInfo.memberIndex;
            auto &old_memberIndex = ptagFormationsItem->m_formationMembers.at(agentid).memberIndex;
            //mebmber index在使用中
            if(ptagFormationsItem->is_using_member_index(new_memberIndex))
            {
                //mebmber index 与 其他agent 的memberindex 冲突
                if(old_memberIndex != new_memberIndex)
                {
                    return false;
                }
            }
            else
            {
                //mebmber index 与旧的不相同，旧的mebmber index移除使用，新的mebmber index添加使用
                if(old_memberIndex != new_memberIndex)
                {
                    ptagFormationsItem->remove_using_member_index(old_memberIndex);
                    ptagFormationsItem->append_using_member_index(new_memberIndex);
                }
            }
            ptagFormationsItem->m_formationMembers.at(agentid) = std::move(_tagFormationMemberInfo);
            return true;
        }
    }
    return false;
}

bool InstagentFormationsPool::is_formation_contains_agent(const QString &_formationSig, const uint64_t &agentid)
{
    QWriteLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_formationSig);
    if(itor != m_formations.end())
    {
        if(itor->second.m_formationMembers.find(agentid) != itor->second.m_formationMembers.end())
        {
            return true;
        }
    }
    return false;
}

InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE InstagentFormationsPool::move_agent_to_formation(const uint64_t& agentid, const QString& _append_formationSig, bool benableautocreatefromation)
{
    if(!benableautocreatefromation && is_formation_exist_by_sig(_append_formationSig))
    {
        return E_AGENT_FORMATION_TYPE_MOVE_TO_FORMATION_NOT_EXIST;
    }
    /////////////////////////////////////////////////////////////////////////////////////
    //是否存在于编队，存在且检查与将要分配的编队是否相同，相同则不处理，不相同的则从旧编队中移除，
    std::optional<InstagentFormationsPool::tagFormationMemberInfo> remove_agent_member_info = std::nullopt;
    std::optional<QString> old_formationSig = get_agent_formation_info_formationSig(agentid);
    if(old_formationSig.has_value())
    {
        if(_append_formationSig == old_formationSig.value())
        {
            return E_AGENT_FORMATION_TYPE_MOVE_TO_NOCHANGE;
        }
        remove_agent_member_info = remove_agent_from_formation(agentid, old_formationSig.value());
    }

    /////////////////////////////////////////////////////////////////////////////////////
    InstagentFormationsPool::tagFormationMemberInfo _agent_member_info;
    if(remove_agent_member_info.has_value())
    {
        _agent_member_info = std::move(remove_agent_member_info.value());
    }
    _agent_member_info.agentId = agentid;
    //添加到将要分配的编队中去
    /////////////////////////////////////////////////////////////////////////////////////
    return append_agent_to_formation(_append_formationSig, std::move(_agent_member_info), benableautocreatefromation);
}

void InstagentFormationsPool::remove_agent_from_formation_to_cycle(const uint64_t& agentid, const QString& _remove_formationSig)
{
    std::optional<InstagentFormationsPool::tagFormationMemberInfo> _agent_member_info = remove_agent_from_formation(agentid, _remove_formationSig);
    /////////////////////////////////////////////////////////////////////////////////////
    //移动到默认编队中
    if(_agent_member_info.has_value())
    {
      append_agent_to_formation("defalut_formation", std::move(_agent_member_info.value()));
    }
    /////////////////////////////////////////////////////////////////////////////////////
}


InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE InstagentFormationsPool::append_agent_to_formation(const QString& _append_formationSig, tagFormationMemberInfo&& _tagFormationMemberInfo, bool benableautocreatefromation)
{
    InstagentFormationsPool::E_AGENT_FORMATION_MOVE_TO_TYPE ret = E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NORMAL;
    QWriteLocker locker(&m_formations_mutex);
    uint64_t agentid = _tagFormationMemberInfo.agentId;
    auto itor = m_formations.find(_append_formationSig);
    if(itor == m_formations.end())
    {
        if(benableautocreatefromation)
        {
            //编队不存在  新增编队
            tagFormationsItem ptagFormationsItem;
            ptagFormationsItem.m_info.m_formationSig = _append_formationSig;
            m_formations.insert(std::make_pair(_append_formationSig, ptagFormationsItem));
            ret = E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NEW_FORMATION;
        }
        else
        {
            ret = E_AGENT_FORMATION_TYPE_MOVE_TO_FORMATION_NOT_EXIST;
        }
    }
    if(ret == E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NORMAL || ret == E_AGENT_FORMATION_TYPE_MOVE_TO_APPEND_NEW_FORMATION)
    {
        /////////////////////////////////////////////////////////////////////////////////////
        tagFormationsItem* ptagFormationsItem = &m_formations.at(_append_formationSig);

        std::unordered_map<uint64_t,tagFormationMemberInfo>& _formationMembers = ptagFormationsItem->m_formationMembers;
        /////////////////////////////////////////////////////////////////////////////////////
        //添加到新编队 需要由编队根据编队序号情况分配memberindex
        _tagFormationMemberInfo.memberIndex = ptagFormationsItem->get_valid_member_index();
        /////////////////////////////////////////////////////////////////////////////////////

        auto _member_itor = _formationMembers.find(_tagFormationMemberInfo.agentId);
        if(_member_itor == _formationMembers.end())
        {
            _formationMembers.insert(std::make_pair(_tagFormationMemberInfo.agentId, std::move(_tagFormationMemberInfo)));
        }
        else
        {
            _member_itor->second = std::move(_tagFormationMemberInfo);
        }

        /////////////////////////////////////////////////////////////////////////////////////
        /// \brief _agent_formations_itor
        ///更新agent 的编队信息
        auto _agent_formations_itor = m_agent_formations.find(agentid);
        if(_agent_formations_itor == m_agent_formations.end())
        {
            m_agent_formations.insert(std::make_pair(agentid, ptagFormationsItem));
        }
        else
        {
            _agent_formations_itor->second = ptagFormationsItem;
        }
        /////////////////////////////////////////////////////////////////////////////////////
    }
    return ret;
}

void iagnt::InstagentFormationsPool::append_formation(const QString& _formationSig,const QString& _formationCode)
{
    tagFormationsItemInfo _tagFormationInfo;
    _tagFormationInfo.m_formationSig = _formationSig;
    _tagFormationInfo.m_formationCode = _formationCode;
    append_formation(std::move(_tagFormationInfo));
}

void InstagentFormationsPool::append_formation(tagFormationsItemInfo && _tagFormationInfo)
{
    QWriteLocker locker(&m_formations_mutex);
    auto itor = m_formations.find(_tagFormationInfo.m_formationSig);
    if(itor == m_formations.end())
    {
        tagFormationsItem _tagFormationsItem;
        _tagFormationsItem.m_info = _tagFormationInfo;
        m_formations.insert(std::make_pair(_tagFormationInfo.m_formationSig, std::move(_tagFormationsItem)));
    }
}

void InstagentFormationsPool::remove_formation_bysig(const QString& _formationSig)
{
    std::vector<InstagentFormationsPool::tagFormationMemberInfo> _agent_member_infos;
    {
        QWriteLocker locker(&m_formations_mutex);
        auto itor = m_formations.find(_formationSig);
        if(itor != m_formations.end())
        {
            tagFormationsItem* ptagFormationsItem = &itor->second;
            const std::unordered_map<uint64_t,tagFormationMemberInfo> &_formationMembers = itor->second.m_formationMembers;
            _agent_member_infos.reserve(_formationMembers.size());
            for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
            {
                ptagFormationsItem->remove_using_member_index(jitor->second.memberIndex);
                auto _agent_formations_itor = m_agent_formations.find(jitor->first);
                if(_agent_formations_itor != m_agent_formations.end())
                {
                    m_agent_formations.erase(_agent_formations_itor);
                }
                _agent_member_infos.push_back(std::move(jitor->second));
            }
            m_formations.erase(itor);
        }
    }

    /////////////////////////////////////////////////////////////////////////////////////
    //移动到默认编队中
    for(int i = 0; i < _agent_member_infos.size(); i++)
    {
        append_agent_to_formation("defalut_formation", std::move(_agent_member_infos.at(i)));
    }
    /////////////////////////////////////////////////////////////////////////////////////
}

void InstagentFormationsPool::remove_formation_bycode(const QString &_formationCode)
{
    std::vector<InstagentFormationsPool::tagFormationMemberInfo> _agent_member_infos;
    {
        QWriteLocker locker(&m_formations_mutex);
        auto itor = std::find_if(m_formations.begin(),
                                 m_formations.end(),[&](const std::unordered_map<QString,tagFormationsItem>::value_type &vt){
                                     return vt.second.m_info.m_formationCode == _formationCode;
                                 });
        if(itor != m_formations.end())
        {
            tagFormationsItem* ptagFormationsItem = &itor->second;
            const std::unordered_map<uint64_t,tagFormationMemberInfo> &_formationMembers = itor->second.m_formationMembers;
            _agent_member_infos.reserve(_formationMembers.size());
            for(auto jitor = _formationMembers.begin(); jitor != _formationMembers.end(); jitor++)
            {
                ptagFormationsItem->remove_using_member_index(jitor->second.memberIndex);
                auto _agent_formations_itor = m_agent_formations.find(jitor->first);
                if(_agent_formations_itor != m_agent_formations.end())
                {
                    m_agent_formations.erase(_agent_formations_itor);
                }
                _agent_member_infos.push_back(std::move(jitor->second));
            }
            m_formations.erase(itor);
        }
    }
    /////////////////////////////////////////////////////////////////////////////////////
    //移动到默认编队中
    for(int i = 0; i < _agent_member_infos.size(); i++)
    {
    append_agent_to_formation("defalut_formation", std::move(_agent_member_infos.at(i)));
    }
    /////////////////////////////////////////////////////////////////////////////////////
}

std::optional<InstagentFormationsPool::tagFormationMemberInfo> InstagentFormationsPool::remove_agent_from_formation(const uint64_t &agentid, const QString &_remove_formationSig)
{
    std::optional<InstagentFormationsPool::tagFormationMemberInfo> remove_agent_member_info = std::nullopt;
    {
        QWriteLocker locker(&m_formations_mutex);
        auto _agent_formations_itor = m_agent_formations.find(agentid);
        if(_agent_formations_itor != m_agent_formations.end())
        {
            tagFormationsItem* ptagFormationsItem = _agent_formations_itor->second;
            if(ptagFormationsItem &&  _remove_formationSig == ptagFormationsItem->m_info.m_formationSig)
            {
                auto _member_itor = ptagFormationsItem->m_formationMembers.find(agentid);
                if(_member_itor != ptagFormationsItem->m_formationMembers.end())
                {
                    ptagFormationsItem->remove_using_member_index(_member_itor->second.memberIndex);
                    remove_agent_member_info = _member_itor->second;
                    ptagFormationsItem->m_formationMembers.erase(_member_itor);
                }
                _agent_formations_itor->second = nullptr;
            }
        }
    }
    return remove_agent_member_info;
}

int32_t InstagentFormationsPool::tagFormationsItem::get_valid_member_index()
{
    int32_t valid_member_index = 0;
    for(int i = 0; i < m_using_member_index.size()+1; i++)
    {
        if(!is_using_member_index(i))
        {
            valid_member_index = i;
            break;
        }
    }
    append_using_member_index(valid_member_index);
    return valid_member_index;
}

void iagnt::InstagentFormationsPool::tagFormationsItem::remove_using_member_index(const int32_t &_memeber_index)
{
    auto itor = m_using_member_index.find(_memeber_index);
    if(itor != m_using_member_index.end())
    {
        m_using_member_index.erase(itor);
    }
}

bool iagnt::InstagentFormationsPool::tagFormationsItem::is_using_member_index(const int32_t &_memeber_index)
{
    auto itor = m_using_member_index.find(_memeber_index);
    if(itor != m_using_member_index.end())
    {
        return true;
    }
    return false;
}

void iagnt::InstagentFormationsPool::tagFormationsItem::append_using_member_index(const int32_t &_memeber_index)
{
    auto itor = m_using_member_index.find(_memeber_index);
    if(itor == m_using_member_index.end())
    {
        m_using_member_index.insert(_memeber_index);
    }
}
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

}   // namespace iwp
