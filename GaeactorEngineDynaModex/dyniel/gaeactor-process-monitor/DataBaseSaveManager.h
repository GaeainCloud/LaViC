#ifndef DATABSESAVEMANAGER_H
#define DATABSESAVEMANAGER_H
#include <src/OriginalMutex.h>
#include <src/OriginalThread.h>
#include <QMutex>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <list>
#include "datadefine.h"
#include "GaeaComm.h"

namespace geactorprocessmonitor {
template<class T>
class SqlSaveInstance
{
public:

    explicit SqlSaveInstance(std::size_t max_pending_items)
        : m_max_pending_items(max_pending_items > 0 ? max_pending_items : 1),
          m_dropped_count(0)
    {};
    ~SqlSaveInstance()
    {
    };
    void append_data(T && _data)
    {
        stdutils::OriMutexLocker locker(&m_data_mutex);
        if(m_data.size() >= m_max_pending_items)
        {
            m_data.pop_front();
            ++m_dropped_count;
        }
        m_data.push_back(std::move(_data));
    };

    bool empty()
    {
        stdutils::OriMutexLocker locker(&m_data_mutex);
        return m_data.empty();
    }

    std::list<T> drain(std::size_t max_items)
    {
        std::list<T> target;
        stdutils::OriMutexLocker locker(&m_data_mutex);
        const std::size_t drain_count = std::min(max_items, m_data.size());
        for(std::size_t index = 0; index < drain_count; ++index)
        {
            target.splice(target.end(), m_data, m_data.begin());
        }
        return target;
    }

    std::size_t clear()
    {
        stdutils::OriMutexLocker locker(&m_data_mutex);
        const std::size_t cleared_count = m_data.size();
        m_data.clear();
        return cleared_count;
    }

    unsigned long long take_dropped_count()
    {
        return m_dropped_count.exchange(0);
    }

private:
    stdutils::OriMutexLock m_data_mutex;
    std::list<T> m_data;
    const std::size_t m_max_pending_items;
    std::atomic<unsigned long long> m_dropped_count;

};
class DataBaseSaveManager
{
public:
    static DataBaseSaveManager& getInstance();
    virtual ~DataBaseSaveManager();

    void save_agentpos_to_db(const tagAgentPos& _tagAgentPos);
    void save_intervalvar_to_db(const tagIntervalVar& _tagIntervalVar);
    void save_ooda_to_db(tagOODAItem&& _tagOODAItem);
    void save_userdef_to_db(tagUserdefItem && _tagUsderdefItem);
    void save_sensorparams_to_db(tagUserdefItem && _tagUsderdefItem);

    void save_action_exec_to_db(tagActionItem && _tagActionItem);
    void save_agent_info_to_db(tagAgentInfoItem && _tagAgentInfoItem);
    void save_rader_params_to_db(tagRaderParamsItem && _tagRaderParamsItem);


    void save_updateSensingGraph_to_db(gaeacomm::SensingConnection && _tagRaderParamsItem);
    void save_targetinfomation_to_db(gaeacomm::TargetInformationBase_ex && _tagRaderParamsItem);
    void save_edgeinfomation_to_db(gaeacomm::EdgeInformation && _tagRaderParamsItem);

    void save_targethanding_to_db(tag_db_targethandinghandleinfo && _tagRaderParamsItem);
    void save_agent_to_db(tag_db_agentinfo && _tagRaderParamsItem);
    void save_simparam_to_db(tag_db_simparam && _tagRaderParamsItem);
    void save_iffcodeinfo_to_db(tag_db_iffcodeinfo && _tagRaderParamsItem);
    void save_frametext_to_db(tag_db_frametext && _tagRaderParamsItem);



    void sqlite_mutex_lock();
    void sqlite_mutex_unlock();
private:

    DataBaseSaveManager();
    void data_deal_savedb_thread_func(void *pParam);
    unsigned long long clear_pending_db_data();
private:
    stdutils::OriThread* m_hSqlite_data_DealThread;
public:
    stdutils::OriMutexLock m_deal_data_mutex;
    stdutils::OriWaitCondition m_deal_data_fullCond;
    stdutils::OriMutexLock m_data_mutex;

private:

    SqlSaveInstance<tagAgentPos_ex> *m_agentpos_sql;
    SqlSaveInstance<tagIntervalVar_ex> *m_intervalvar_sql;
    SqlSaveInstance<tagOODAItem> *m_ooda_sql;    
    SqlSaveInstance<tagUserdefItem> *m_userdef_sql;
    SqlSaveInstance<tagActionItem> *m_action_exec_sql;
    SqlSaveInstance<tagUserdefItem> *m_sensorparams_sql;
    SqlSaveInstance<tagAgentInfoItem> *m_agentinfo_sql;

    SqlSaveInstance<tagRaderParamsItem> *m_raderparams_sql;


    SqlSaveInstance<gaeacomm::SensingConnection> *m_updateSensingGraph_sql;
    SqlSaveInstance<gaeacomm::TargetInformationBase_ex> *m_targetinfomation_sql;
    SqlSaveInstance<gaeacomm::EdgeInformation> *m_edgeinfomation_sql;
    SqlSaveInstance<tag_db_targethandinghandleinfo> *m_targethanding_sql;
    SqlSaveInstance<tag_db_agentinfo> *m_agent_sql;
    SqlSaveInstance<tag_db_simparam> *m_simparam_sql;
    SqlSaveInstance<tag_db_iffcodeinfo> *m_iffcodeinfo_sql;
    SqlSaveInstance<tag_db_frametext> *m_frametext_sql;



    QMutex *m_sqlite_mutex;
    std::atomic<unsigned long long> m_sqlite_save_failure_count;
    std::atomic<unsigned long long> m_queue_drop_count;
    std::atomic<unsigned long long> m_quota_drop_count;
    unsigned long long m_debug_database_max_bytes;
    std::size_t m_max_batch_items;
};

};

#endif // DATABSESAVEMANAGER_H
