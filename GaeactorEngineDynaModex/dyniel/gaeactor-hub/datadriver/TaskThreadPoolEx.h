#ifndef TASKTHREAD_POOL_EX_H
#define TASKTHREAD_POOL_EX_H

#include "TaskThreadPool.h"
#include "head_define.h"
#include "eventdriverparamdefine.h"

#include "easy/profiler.h"

#include "./src/OriginalDateTime.h"
#include "GaeaComm.h"
#include "../configmanager.h"
#include "loghelper.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <set>

namespace threadpoolutils {
inline bool lavic_runtime_step_trace_log_enabled()
{
    const char* value = std::getenv("LAVIC_RUNTIME_STEP_TRACE_LOG");
    return value && value[0] != '\0' && !(value[0] == '0' && value[1] == '\0');
}

inline UINT64 safeElapsedTicks(UINT64 begin, UINT64 end)
{
    if(begin == 0 || end < begin)
    {
        return 0;
    }
    return end - begin;
}

inline double safeElapsedMillisFromMicros(UINT64 begin, UINT64 end)
{
    return static_cast<double>(safeElapsedTicks(begin, end)) / 1000.0;
}

//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）
typedef std::function<void (BaseDataDriver *)> deal_driver_func_callback;


#ifdef USING_QTHREADPOOL
#include "basedatadriver.h"

//任务模板
template<typename T>
class ThreadDriverTaskProcessor: public QRunnable
{
public:
    ThreadDriverTaskProcessor(deal_driver_func_callback _pCallbackfunc,
                            const T& param1)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_param1(std::move(param1))
    {
    }
    virtual ~ThreadDriverTaskProcessor(){}
    virtual void run() override
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(m_param1);
        }
    }
private:
    deal_driver_func_callback m_pCallbackfunc;
    T m_param1;
};
#else

//任务模板
template<typename T>
class ThreadDriverTaskProcessor
{
public:
    ThreadDriverTaskProcessor(deal_driver_func_callback _pCallbackfunc,
                        const T& param1)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_param1(std::move(param1))
    {
    }
    virtual ~ThreadDriverTaskProcessor(){}
    void operator()()
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(m_param1);
        }
    }

private:
    deal_driver_func_callback m_pCallbackfunc;
    T m_param1;
};
#endif


template<typename T>
class DriverPoolStepProcessor
{
public:
    struct tagStepProcessItem
    {
        UINT64 _data_index;
        T* pDriver;
    };

    struct StepProcessorStats
    {
        UINT64 need_deal_num = 0;
        UINT64 data_deal_index = 0;
        UINT64 batch_generation = 0;
        int active_workers = 0;
        int max_workers = 0;
        bool can_next_step = true;
        bool worker_queue_empty = true;
        bool step_batch_cancelled = false;
        bool completion_callback_dispatched = false;
        size_t pending_driver_queue_size = 0;
        size_t quarantined_driver_size = 0;
        std::string active_driver_summary;
        std::string quarantined_driver_summary;
    };

    typedef std::function<void (T *)> deal_timer_driver_func_callback;
    typedef std::function<void ()> deal_step_refresh_event_callback;
    typedef std::function<bool ()> step_batch_valid_func_callback;

    DriverPoolStepProcessor(const std::string& poolname, UINT32 usingThreads = 1, int priority = QThread::TimeCriticalPriority)
        :m_need_deal_num(0)
        ,m_data_deal_index(0)
        ,m_pWorkerThreadPool(nullptr)
        ,m_bdeal_next_step(true)
        ,m_begin_step_timestamp(0)
        ,m_pos_update_step_timestamp(0)
        ,m_end_step_timestamp(0)
        ,m_priority(priority)
        ,m_max_workers((usingThreads > 0) ? static_cast<int>(usingThreads) : 1)
        ,m_active_workers(0)
        ,m_step_batch_generation(0)
        ,m_step_completion_generation(0)
        ,m_active_driver_seq(0)
        ,m_deal_timer_driver_func_callback(nullptr)
        ,m_deal_step_refresh_event_callback(nullptr)
        ,m_step_batch_valid_func_callback(nullptr)
        ,m_step_batch_cancelled(false)
    {
        m_pWorkerThreadPool = new TaskThreadPool::ThreadPool(usingThreads, m_priority);
    };


    void set_deal_event_func_callback(deal_timer_driver_func_callback _deal_timer_driver_func_callback,
                                      deal_step_refresh_event_callback _deal_step_refresh_event_callback)
    {
        m_deal_timer_driver_func_callback = std::move(_deal_timer_driver_func_callback);
        m_deal_step_refresh_event_callback = std::move(_deal_step_refresh_event_callback);
    };

    void set_step_batch_valid_func_callback(step_batch_valid_func_callback _step_batch_valid_func_callback)
    {
        m_step_batch_valid_func_callback = std::move(_step_batch_valid_func_callback);
    };

    ~DriverPoolStepProcessor()
    {
        if(m_pWorkerThreadPool != nullptr)
        {
            delete m_pWorkerThreadPool;
        }
    };

    bool reset_deal_queue_to_start()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        const int active_workers = m_active_workers.load();
        if(active_workers > 0)
        {
            std::stringstream str;
            str<<"agent_step-----refuse_reset_with_active_workers "
               <<geactorhub::ConfigManager::getInstance().sim_timestamp()
               <<" active "<<active_workers
               <<" batch_gen "<<m_step_batch_generation.load();
            const std::string active_summary = active_driver_summary();
            if(!active_summary.empty())
            {
                str<<" active_drivers ["<<active_summary<<"]";
            }
            TRACE_LOG_PRINT_EX2(str);
            set_is_can_next_step(false);
            return false;
        }
        m_need_deal_num = 0;
        m_data_deal_index = 0;
        m_step_batch_cancelled.store(false);
        m_step_batch_generation.fetch_add(1);
        m_step_completion_generation.store(0);
        m_pWorkerThreadPool->reset_task_queue_to_start();
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues.clear();
        }
        {
            stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
            for(auto itor = m_active_driver_infos.begin(); itor != m_active_driver_infos.end();)
            {
                if(!itor->second.pDriver ||
                   m_quarantined_drivers.find(itor->second.pDriver) == m_quarantined_drivers.end())
                {
                    itor = m_active_driver_infos.erase(itor);
                }
                else
                {
                    ++itor;
                }
            }
        }
        return true;
    };


    void dealStepWake()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        try_schedule_workers();
    };

    void appendDrivers(std::list<tagStepProcessItem> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues = std::move(_driver_queues);
            m_need_deal_num = m_driver_queues.size();
        }
    };

    bool deal_step_task_with_reset_append_deal(std::list<tagStepProcessItem> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        if(!reset_deal_queue_to_start())
        {
            return false;
        }
        set_is_can_next_step(false);
        appendDrivers(std::move(_driver_queues));
        dealStepWake();
        return true;
    };

    void interrupt_current_step_batch(bool force_complete = false)
    {
        cancel_step_batch();
        if(force_complete)
        {
            detach_cancelled_active_workers();
            return;
        }
        deal_check_finished_event();
    };

    bool set_is_can_next_step(bool bCan)
    {
        const bool wasCan = m_bdeal_next_step.exchange(bCan);
        if(wasCan == bCan)
        {
            return false;
        }
        if(!bCan)
        {
            UINT64 CUR = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
            double newStep_freq_dt = safeElapsedMillisFromMicros(m_begin_step_timestamp.load(), CUR);
            m_begin_step_timestamp = CUR;
            geactorhub::ConfigManager::getInstance().set_step_call_freq_dt(newStep_freq_dt);

//            std::cout <<" -------------------------------- "<<geactorhub::ConfigManager::getInstance().step_call_freq_dt()<<" avg "<<geactorhub::ConfigManager::getInstance().step_call_freq_dt_avg()<<"\n";
        }
        else
        {
            m_end_step_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
            const UINT64 begin = m_begin_step_timestamp.load();
            double pos_cost = safeElapsedMillisFromMicros(begin, m_pos_update_step_timestamp.load());
            double complete_cost = safeElapsedMillisFromMicros(begin, m_end_step_timestamp.load());
            geactorhub::ConfigManager::getInstance().set_step_pos_update_cost(pos_cost);
            geactorhub::ConfigManager::getInstance().set_step_complete_update_cost(complete_cost);

            if(lavic_runtime_step_trace_log_enabled())
            {
                std::stringstream str;
                str<<"sim_timestamp "<<geactorhub::ConfigManager::getInstance().sim_timestamp()<< " step cost pos update "<< pos_cost<<" ms complete_cost "<< complete_cost<<" ms\n";
                TRACE_LOG_PRINT_EX2(str);
            }
        }
        return true;
    }

    bool is_can_next_step()
    {
        return m_bdeal_next_step.load() && m_active_workers.load() == 0;
    };

    UINT64 current_batch_generation() const
    {
        return m_step_batch_generation.load();
    };

    bool isDealEventEmpty()
    {
        bool bEndFinished = false;
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            if(m_need_deal_num == m_data_deal_index &&
               m_driver_queues.empty() &&
               m_pWorkerThreadPool->isTaskQueueEmpty() &&
               m_active_workers.load() == 0)
            {
                bEndFinished = true;
            }
        }
        return bEndFinished;
    };

    StepProcessorStats runtime_stats()
    {
        StepProcessorStats stats;
        stats.need_deal_num = m_need_deal_num.load();
        stats.data_deal_index = m_data_deal_index.load();
        stats.batch_generation = m_step_batch_generation.load();
        stats.active_workers = m_active_workers.load();
        stats.max_workers = m_max_workers;
        stats.can_next_step = m_bdeal_next_step.load();
        stats.worker_queue_empty = m_pWorkerThreadPool ? m_pWorkerThreadPool->isTaskQueueEmpty() : true;
        stats.step_batch_cancelled = m_step_batch_cancelled.load();
        stats.completion_callback_dispatched = m_step_completion_generation.load() == stats.batch_generation;
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            stats.pending_driver_queue_size = m_driver_queues.size();
        }
        stats.active_driver_summary = active_driver_summary();
        stats.quarantined_driver_size = quarantined_driver_size();
        stats.quarantined_driver_summary = quarantined_driver_summary();
        return stats;
    }
private:
    void data_deal_step_thread_func(UINT64 worker_generation)
    {
        for(;;)
        {
            if(worker_generation != m_step_batch_generation.load())
            {
                release_worker_and_exit(worker_generation);
                return;
            }
            cancel_invalid_step_batch_if_needed();
            if(m_step_batch_cancelled.load())
            {
                release_worker_and_exit(worker_generation);
                return;
            }

            tagStepProcessItem item;
            bool bDeal = false;
            {
                stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
                if(!m_driver_queues.empty())
                {
                    item = std::move(m_driver_queues.front());
                    m_driver_queues.pop_front();
                    bDeal = true;
                }
            }

            cancel_invalid_step_batch_if_needed();
            if(bDeal && m_step_batch_cancelled.load())
            {
                m_data_deal_index.fetch_add(1);
                bDeal = false;
            }

            if(!bDeal)
            {
                release_worker_and_exit(worker_generation);
                return;
            }
            if(is_driver_quarantined(item.pDriver))
            {
                m_data_deal_index.fetch_add(1);
                this->deal_check_finished_event();
                continue;
            }

            const UINT64 item_generation = worker_generation;
            const UINT64 active_key = m_active_driver_seq.fetch_add(1) + 1;
            const UINT64 driver_start_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            const std::string driver_label = build_driver_label(item);
            mark_active_driver(active_key, item.pDriver, driver_label, driver_start_ms);
            try
            {
                this->deal_timer_driver_func(item.pDriver);
            }
            catch(...)
            {
                std::stringstream str;
                str<<"agent_step-----worker_exception "
                   <<geactorhub::ConfigManager::getInstance().sim_timestamp();
                TRACE_LOG_PRINT_EX2(str);
            }
            const UINT64 driver_end_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
            const UINT64 driver_cost_ms = safeElapsedTicks(driver_start_ms, driver_end_ms);
            clear_active_driver(active_key);
            log_slow_driver_if_needed(driver_label, driver_cost_ms, item_generation);
            if(item_generation != m_step_batch_generation.load())
            {
                std::stringstream str;
                str<<"agent_step-----stale_worker_return_after_generation_switch "
                   <<geactorhub::ConfigManager::getInstance().sim_timestamp()
                   <<" item_generation "<<item_generation
                   <<" current_generation "<<m_step_batch_generation.load()
                   <<" cost_ms "<<driver_cost_ms
                   <<" "<<driver_label;
                TRACE_LOG_PRINT_EX2(str);
                release_worker_and_exit(item_generation);
                return;
            }
            m_data_deal_index.fetch_add(1);
            this->deal_check_finished_event();
        }
    };


    void deal_check_finished_event()
    {
        if(!isDealEventEmpty())
        {
            return;
        }

        const UINT64 current_generation = m_step_batch_generation.load();
        UINT64 completed_generation = m_step_completion_generation.load();
        while(completed_generation != current_generation)
        {
            if(m_step_completion_generation.compare_exchange_weak(completed_generation, current_generation))
            {
                m_pos_update_step_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
                if(m_step_batch_cancelled.load())
                {
                    set_is_can_next_step(true);
                    return;
                }
                if(m_deal_step_refresh_event_callback)
                {
                    m_deal_step_refresh_event_callback();
                }
                return;
            }
        }
    };

    bool is_step_batch_valid() const
    {
        if(!m_step_batch_valid_func_callback)
        {
            return true;
        }

        return m_step_batch_valid_func_callback();
    }

    void cancel_invalid_step_batch_if_needed()
    {
        if(m_step_batch_cancelled.load() || is_step_batch_valid())
        {
            return;
        }

        cancel_step_batch();
    }

    void cancel_step_batch()
    {
        if(m_step_batch_cancelled.exchange(true))
        {
            return;
        }

        int64_t discard_num = 0;
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            discard_num = static_cast<int64_t>(m_driver_queues.size());
            m_driver_queues.clear();
        }

        if(discard_num > 0)
        {
            m_data_deal_index.fetch_add(discard_num);
        }
    }

    void detach_cancelled_active_workers()
    {
        {
            stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
            for(const auto& item : m_active_driver_infos)
            {
                if(item.second.pDriver)
                {
                    m_quarantined_drivers.insert(item.second.pDriver);
                }
            }
        }

        m_active_workers.store(0);
        m_data_deal_index.store(m_need_deal_num.load());
        m_step_batch_generation.fetch_add(1);
        m_step_completion_generation.store(m_step_batch_generation.load());
        set_is_can_next_step(true);
    }

    int pending_driver_count()
    {
        stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
        return static_cast<int>(m_driver_queues.size());
    }

    void release_worker_and_exit(UINT64 worker_generation)
    {
        if(worker_generation != m_step_batch_generation.load())
        {
            return;
        }

        decrement_active_worker();

        if(worker_generation == m_step_batch_generation.load())
        {
            this->deal_check_finished_event();
        }
    }

    void decrement_active_worker()
    {
        int prev = m_active_workers.fetch_sub(1);
        if(prev <= 0)
        {
            m_active_workers.store(0);
        }
    }

    void try_schedule_workers()
    {
        if(!m_pWorkerThreadPool)
        {
            return;
        }

        const int pending = pending_driver_count();
        if(pending <= 0)
        {
            this->deal_check_finished_event();
            return;
        }

        const int desired_workers = (pending < m_max_workers) ? pending : m_max_workers;
        const UINT64 worker_generation = m_step_batch_generation.load();
        int active = m_active_workers.load();
        while(active < desired_workers)
        {
            if(m_active_workers.compare_exchange_weak(active, active + 1))
            {
                if(worker_generation != m_step_batch_generation.load() || m_step_batch_cancelled.load())
                {
                    decrement_active_worker();
                    this->deal_check_finished_event();
                    return;
                }
                try
                {
                    m_pWorkerThreadPool->enqueue_task(NEW_OPREATE ThreadWorkProcessor(std::bind(&DriverPoolStepProcessor::data_deal_step_thread_func,this,worker_generation)), m_priority);
                }
                catch(...)
                {
                    decrement_active_worker();
                    this->deal_check_finished_event();
                    return;
                }
            }
        }
    }

    void deal_timer_driver_func(T *pBaseDataDriver)
    {
        if(m_deal_timer_driver_func_callback && pBaseDataDriver)
        {
            m_deal_timer_driver_func_callback(pBaseDataDriver);
        }
    }

    std::string build_driver_label(const tagStepProcessItem& item)
    {
        std::stringstream str;
        str<<"idx "<<item._data_index;
        if(item.pDriver)
        {
            str<<" id "<<item.pDriver->id()
               <<" instagent "<<item.pDriver->get_instagent_id()
               <<" type "<<static_cast<int>(item.pDriver->driver_type())
               <<" key "<<item.pDriver->agentkey().toStdString()
               <<" name "<<item.pDriver->getAgentName().toStdString();
        }
        else
        {
            str<<" null_driver";
        }
        return str.str();
    }

    struct ActiveDriverInfo
    {
        T* pDriver = nullptr;
        std::string label;
    };

    void mark_active_driver(UINT64 active_key, T* pDriver, const std::string& driver_label, UINT64 start_ms)
    {
        std::stringstream str;
        str<<driver_label<<" start_ms "<<start_ms;
        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        m_active_driver_infos[active_key] = ActiveDriverInfo{pDriver, str.str()};
    }

    void clear_active_driver(UINT64 active_key)
    {
        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        auto itor = m_active_driver_infos.find(active_key);
        if(itor != m_active_driver_infos.end())
        {
            if(itor->second.pDriver)
            {
                m_quarantined_drivers.erase(itor->second.pDriver);
            }
            m_active_driver_infos.erase(itor);
        }
    }

    bool is_driver_quarantined(T* pDriver)
    {
        if(!pDriver)
        {
            return false;
        }

        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        return m_quarantined_drivers.find(pDriver) != m_quarantined_drivers.end();
    }

    std::string active_driver_summary()
    {
        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        if(m_active_driver_infos.empty())
        {
            return std::string();
        }

        std::stringstream str;
        bool first = true;
        for(const auto& item : m_active_driver_infos)
        {
            if(!first)
            {
                str<<" | ";
            }
            first = false;
            str<<item.second.label;
        }
        return str.str();
    }

    size_t quarantined_driver_size()
    {
        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        return m_quarantined_drivers.size();
    }

    std::string quarantined_driver_summary()
    {
        stdutils::OriMutexLocker locker(&m_active_driver_infos_mutex);
        if(m_quarantined_drivers.empty())
        {
            return std::string();
        }

        std::stringstream str;
        bool first = true;
        for(T* driver : m_quarantined_drivers)
        {
            if(!first)
            {
                str<<" | ";
            }
            first = false;
            str<<static_cast<const void*>(driver);
        }
        return str.str();
    }

    void log_slow_driver_if_needed(const std::string& driver_label, UINT64 cost_ms, UINT64 item_generation)
    {
        if(cost_ms < 200)
        {
            return;
        }

        std::stringstream str;
        str<<"agent_step-----slow_driver_step "
           <<geactorhub::ConfigManager::getInstance().sim_timestamp()
           <<" generation "<<item_generation
           <<" cost_ms "<<cost_ms
           <<" "<<driver_label;
        TRACE_LOG_PRINT_EX2(str);
    }
private:
    std::atomic_int64_t m_need_deal_num;
    std::atomic_int64_t m_data_deal_index;
    TaskThreadPool::ThreadPool * m_pWorkerThreadPool;
    stdutils::OriMutexLock m_driver_queues_mutex;
    std::list<tagStepProcessItem> m_driver_queues;
    std::atomic_bool m_bdeal_next_step;
    std::atomic_uint64_t m_begin_step_timestamp;
    std::atomic_uint64_t m_pos_update_step_timestamp;
    std::atomic_uint64_t m_end_step_timestamp;
    int m_priority;
    int m_max_workers;
    std::atomic_int m_active_workers;
    std::atomic_uint64_t m_step_batch_generation;
    std::atomic_uint64_t m_step_completion_generation;
    std::atomic_uint64_t m_active_driver_seq;
    stdutils::OriMutexLock m_active_driver_infos_mutex;
    std::map<UINT64, ActiveDriverInfo> m_active_driver_infos;
    std::set<T*> m_quarantined_drivers;

    deal_timer_driver_func_callback m_deal_timer_driver_func_callback;
    deal_step_refresh_event_callback m_deal_step_refresh_event_callback;
    step_batch_valid_func_callback m_step_batch_valid_func_callback;
    std::atomic_bool m_step_batch_cancelled;

};

enum E_EVENT_DEAL_LEVEL
{
    E_EVENT_DEAL_LEVEL_BY_STEP_EMPTY,
    E_EVENT_DEAL_LEVEL_BY_STEP,
    E_EVENT_DEAL_LEVEL_BY_EVENT_GENERATE,
};
#define USING_VECTOR_BUFFER

#define USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL

typedef std::function<void (const E_EVENT_DEAL_LEVEL& e_event_deal_level)> deal_event_refresh_event_callback;

template<typename T>
class DriverPoolEventProcessor
{
public:
    typedef std::function<void (const T &)> deal_event_func_callback;

    struct EventProcessorStats
    {
        int64_t need_deal_num = 0;
        int64_t data_deal_index = 0;
        int64_t data_deal_index_finished = 0;
        UINT64 batch_generation = 0;
        UINT64 completion_generation = 0;
        int active_workers = 0;
        int max_workers = 0;
        bool can_next_step = true;
        bool worker_queue_empty = true;
        bool event_batch_cancelled = false;
        size_t pending_driver_queue_size = 0;
    };

    DriverPoolEventProcessor(const E_EVENT_DEAL_LEVEL& e_event_deal_level,const std::string& poolname, UINT32 usingThreads = 1, int priority = QThread::TimeCriticalPriority)
        :m_need_deal_num(0)
        ,m_data_deal_index(0)
        ,m_data_deal_index_finished(0)
        ,m_pWorkerThreadPool(nullptr)
        ,m_bdeal_next_step(true)
        ,m_begin_step_timestamp(0)
        ,m_end_step_timestamp(0)
        ,m_priority(priority)
        ,m_max_workers((usingThreads > 0) ? static_cast<int>(usingThreads) : 1)
        ,m_active_workers(0)
        ,m_event_batch_generation(0)
        ,m_event_completion_generation(0)
        ,m_finished_active_stall_since_ms(0)
        ,m_deal_timer_driver_func_callback(nullptr)
        ,m_deal_step_refresh_event_callback(nullptr)
        ,m_e_event_deal_level(e_event_deal_level)
        ,m_event_batch_cancelled(false)
    {
        m_pWorkerThreadPool = new TaskThreadPool::ThreadPool(usingThreads, m_priority);
    };

    void set_deal_event_func_callback(deal_event_func_callback _deal_timer_driver_func_callback,
                                      deal_event_refresh_event_callback _deal_step_refresh_event_callback)
    {
        m_deal_timer_driver_func_callback = std::move(_deal_timer_driver_func_callback);
        m_deal_step_refresh_event_callback = std::move(_deal_step_refresh_event_callback);
    };


    ~DriverPoolEventProcessor()
    {
        if(m_pWorkerThreadPool != nullptr)
        {
            delete m_pWorkerThreadPool;
        }
    };

    void reset_deal_queue_to_start()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        m_need_deal_num = 0;
        m_data_deal_index = 0;
        m_data_deal_index_finished = 0;
        m_event_batch_cancelled.store(false);
        m_event_batch_generation.fetch_add(1);
        m_event_completion_generation.store(0);
        m_finished_active_stall_since_ms.store(0);
        m_active_workers.store(0);
        m_pWorkerThreadPool->reset_task_queue_to_start();
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues.clear();
        }
        set_is_can_next_step(false);
    };

    void dealStepWake()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        try_schedule_workers();
    };
#ifdef USING_VECTOR_BUFFER
    void appendDrivers(std::vector<T> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues = std::move(_driver_queues);
            m_need_deal_num = m_driver_queues.size();
        }
    };
#else
    void appendDrivers(std::list<T> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues = std::move(_driver_queues);
            m_need_deal_num = m_driver_queues.size();
        }
    };
#endif

#ifdef USING_VECTOR_BUFFER
    void deal_step_task_with_reset_append_deal(std::vector<T> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        reset_deal_queue_to_start();
        appendDrivers(std::move(_driver_queues));
        dealStepWake();
    };
#else
    void deal_step_task_with_reset_append_deal(std::list<T> &&_driver_queues)
    {
        EASY_FUNCTION(profiler::colors::Blue)
        reset_deal_queue_to_start();
        appendDrivers(std::move(_driver_queues));
        dealStepWake();
    };
#endif

    void discard_pending_events()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        m_event_batch_cancelled.store(true);
        m_event_completion_generation.store(m_event_batch_generation.load());
        if(m_pWorkerThreadPool)
        {
            m_pWorkerThreadPool->reset_task_queue_to_start();
        }

#ifdef USING_VECTOR_BUFFER
        const int64_t need_num = m_need_deal_num.load();
        const int64_t claimed_num = m_data_deal_index.exchange(need_num);
        if(need_num > claimed_num)
        {
            m_data_deal_index_finished.fetch_add(need_num - claimed_num);
        }
        if(m_active_workers.load() == 0)
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues.clear();
        }
#else
        int64_t discard_num = 0;
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            discard_num = static_cast<int64_t>(m_driver_queues.size());
            m_driver_queues.clear();
        }
        if(discard_num > 0)
        {
            m_data_deal_index.fetch_add(discard_num);
        }
#endif
        if(!m_bdeal_next_step.load())
        {
            set_is_can_next_step(true);
        }
    };



    void set_is_can_next_step(bool bCan)
    {
        const bool wasCan = m_bdeal_next_step.exchange(bCan);
        if(wasCan == bCan)
        {
            return;
        }
        if(!bCan)
        {
            m_begin_step_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();
        }
        else
        {
            m_end_step_timestamp = stdutils::OriDateTime::getCurrentUTCTimeStampMicros();

            if(lavic_runtime_step_trace_log_enabled())
            {
                double cost = safeElapsedMillisFromMicros(m_begin_step_timestamp.load(), m_end_step_timestamp.load());
                std::stringstream str;
                str<< " eventdeal eventnum "<<m_data_deal_index<<" cost deal_event "<< cost<<" ms \n";
                TRACE_LOG_PRINT_EX2(str);
            }
        }
    }

    bool is_can_next_step()
    {
        return m_bdeal_next_step.load() && m_active_workers.load() == 0;
    };

    EventProcessorStats runtime_stats()
    {
        EventProcessorStats stats;
        stats.need_deal_num = m_need_deal_num.load();
        stats.data_deal_index = m_data_deal_index.load();
        stats.data_deal_index_finished = m_data_deal_index_finished.load();
        stats.batch_generation = m_event_batch_generation.load();
        stats.completion_generation = m_event_completion_generation.load();
        stats.active_workers = m_active_workers.load();
        stats.max_workers = m_max_workers;
        stats.can_next_step = is_can_next_step();
        stats.worker_queue_empty = m_pWorkerThreadPool ? m_pWorkerThreadPool->isTaskQueueEmpty() : true;
        stats.event_batch_cancelled = m_event_batch_cancelled.load();
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            stats.pending_driver_queue_size = m_driver_queues.size();
        }
        return stats;
    }

    bool complete_quiescent_batch()
    {
        if(isDealEventFinished())
        {
            return true;
        }

        const auto stats = runtime_stats();
        const bool all_events_claimed =
            stats.data_deal_index >= stats.need_deal_num &&
            stats.pending_driver_queue_size == 0;
        bool all_events_finished =
            stats.data_deal_index_finished >= stats.need_deal_num;
        const bool no_live_work_left =
            stats.active_workers == 0 || all_events_finished;
        const bool no_relevant_worker_tail =
            stats.worker_queue_empty || all_events_finished;
        if(!all_events_claimed || !no_live_work_left || !no_relevant_worker_tail)
        {
            return false;
        }

#ifdef USING_VECTOR_BUFFER
        if(m_data_deal_index_finished.load() < m_need_deal_num.load())
        {
            m_data_deal_index_finished.store(m_need_deal_num.load());
            all_events_finished = true;
        }
#endif
        if(all_events_finished && m_pWorkerThreadPool && !stats.worker_queue_empty)
        {
            m_pWorkerThreadPool->reset_task_queue_to_start();
        }
        if(m_active_workers.load() != 0 &&
           m_data_deal_index_finished.load() >= m_need_deal_num.load())
        {
            m_active_workers.store(0);
        }
        deal_check_finished_event();
        return isDealEventFinished();
    }

    bool recover_finished_counter_stall(UINT64 wait_ms = 200)
    {
        if(!is_event_counter_complete_for_recovery())
        {
            m_finished_active_stall_since_ms.store(0);
            return false;
        }

        if(m_active_workers.load() <= 0)
        {
            m_finished_active_stall_since_ms.store(0);
            return false;
        }

        const UINT64 now_ms = stdutils::OriDateTime::getCurrentUTCTimeStampMSecs();
        UINT64 since_ms = m_finished_active_stall_since_ms.load();
        if(since_ms == 0)
        {
            UINT64 expected = 0;
            m_finished_active_stall_since_ms.compare_exchange_strong(expected, now_ms);
            return false;
        }

        if(now_ms >= since_ms && now_ms - since_ms < wait_ms)
        {
            return false;
        }

        m_active_workers.store(0);
        m_finished_active_stall_since_ms.store(0);
        m_event_completion_generation.store(m_event_batch_generation.load());
        if(!m_bdeal_next_step.load())
        {
            set_is_can_next_step(true);
        }
        return true;
    }

    bool isDealEventFinished()
    {
        if(m_event_batch_cancelled.load())
        {
            return true;
        }

        bool bEndFinished = false;
        {
#ifdef USING_VECTOR_BUFFER
            if((m_data_deal_index >= m_need_deal_num) &&
               (m_data_deal_index_finished >= m_need_deal_num) &&
               m_pWorkerThreadPool->isTaskQueueEmpty() &&
               m_active_workers.load() == 0)
            {
                bEndFinished = true;
            }
#else
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);

            if(m_need_deal_num == m_data_deal_index &&
               m_driver_queues.empty() &&
               m_pWorkerThreadPool->isTaskQueueEmpty() &&
               m_active_workers.load() == 0)
            {
                bEndFinished = true;
            }
#endif
        }
        return bEndFinished;
    };

private:
    void data_deal_step_thread_func()
    {
        const UINT64 worker_generation = m_event_batch_generation.load();
        for(;;)
        {
            if(worker_generation != m_event_batch_generation.load())
            {
                return;
            }
            if(m_event_batch_cancelled.load())
            {
                release_worker_and_exit(worker_generation);
                return;
            }

#ifdef USING_VECTOR_BUFFER
            T item;
            bool bDeal = false;
            {
                int64_t item_index = m_data_deal_index.load();
                const int64_t need_num = m_need_deal_num.load();
                while(item_index < need_num)
                {
                    if(m_data_deal_index.compare_exchange_weak(item_index, item_index + 1))
                    {
                        item = std::move(m_driver_queues[item_index]);
                        bDeal = true;
                        break;
                    }
                }
            }

            if(!bDeal)
            {
                release_worker_and_exit(worker_generation);
                return;
            }

            if(m_event_batch_cancelled.load())
            {
                m_data_deal_index_finished++;
                continue;
            }

            try
            {
                this->m_deal_timer_driver_func_callback(item);
            }
            catch(...)
            {
                std::stringstream str;
                str<<"event_deal-----worker_exception "
                   <<geactorhub::ConfigManager::getInstance().sim_timestamp()
                   <<" batch_gen "<<worker_generation;
                TRACE_LOG_PRINT_EX2(str);
            }
            m_data_deal_index_finished++;
#else
            T item;
            bool bDeal = false;
            {
                stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
                if(!m_driver_queues.empty())
                {
                    item = std::move(m_driver_queues.front());
                    m_driver_queues.pop_front();
                    bDeal = true;
                }
            }

            if(!bDeal)
            {
                release_worker_and_exit(worker_generation);
                return;
            }

            if(m_event_batch_cancelled.load())
            {
                m_data_deal_index++;
                continue;
            }

            try
            {
                this->m_deal_timer_driver_func_callback(item);
            }
            catch(...)
            {
                std::stringstream str;
                str<<"event_deal-----worker_exception "
                   <<geactorhub::ConfigManager::getInstance().sim_timestamp()
                   <<" batch_gen "<<worker_generation;
                TRACE_LOG_PRINT_EX2(str);
            }
            m_data_deal_index++;
#endif
            this->deal_check_finished_event();
        }
    };

    void deal_check_finished_event()
    {
        if(!isDealEventFinished())
        {
            return;
        }

        const UINT64 current_generation = m_event_batch_generation.load();
        UINT64 completed_generation = m_event_completion_generation.load();
        while(completed_generation != current_generation)
        {
            if(!m_event_completion_generation.compare_exchange_weak(completed_generation, current_generation))
            {
                continue;
            }
            m_finished_active_stall_since_ms.store(0);
#ifdef USING_GENERATE_EVENTS_ONLY_BY_TRIGGER_REFRESH_MANAUAL
            //std::cout<<"------------------------------ event deal finished  "<< m_data_deal_index_finished <<" "<<m_need_deal_num<<" \n";
            this->set_is_can_next_step(true);
#endif
            if(m_deal_step_refresh_event_callback)
            {
                m_deal_step_refresh_event_callback(m_e_event_deal_level);
            }
            return;
        }
    };

    int pending_driver_count()
    {
#ifdef USING_VECTOR_BUFFER
        const int64_t pending = m_need_deal_num.load() - m_data_deal_index.load();
        return pending > 0 ? static_cast<int>(pending) : 0;
#else
        stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
        return static_cast<int>(m_driver_queues.size());
#endif
    }

    bool is_event_counter_complete_for_recovery()
    {
        if(!m_pWorkerThreadPool || !m_pWorkerThreadPool->isTaskQueueEmpty())
        {
            return false;
        }
        // Cancelled event batches can leave m_active_workers stale when queued
        // worker tasks are discarded before they run release_worker_and_exit().
        // Once all counters are complete, allow the stall recovery path to
        // clear that stale active count and drain direct echo events.
#ifdef USING_VECTOR_BUFFER
        const int64_t need_num = m_need_deal_num.load();
        return need_num > 0 &&
               m_data_deal_index.load() >= need_num &&
               m_data_deal_index_finished.load() >= need_num;
#else
        stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
        return m_need_deal_num.load() > 0 &&
               m_need_deal_num.load() == m_data_deal_index.load() &&
               m_driver_queues.empty();
#endif
    }

    void release_worker_and_exit(UINT64 worker_generation)
    {
        if(worker_generation != m_event_batch_generation.load())
        {
            return;
        }

        int prev = m_active_workers.fetch_sub(1);
        if(prev <= 0)
        {
            m_active_workers.store(0);
        }
        if(prev <= 1)
        {
            m_finished_active_stall_since_ms.store(0);
        }

        this->deal_check_finished_event();
    }

    void try_schedule_workers()
    {
        if(!m_pWorkerThreadPool)
        {
            return;
        }

        const int pending = pending_driver_count();
        if(pending <= 0)
        {
            this->deal_check_finished_event();
            return;
        }

        const int desired_workers = (pending < m_max_workers) ? pending : m_max_workers;
        int active = m_active_workers.load();
        while(active < desired_workers)
        {
            if(m_active_workers.compare_exchange_weak(active, active + 1))
            {
                m_finished_active_stall_since_ms.store(0);
                m_pWorkerThreadPool->enqueue_task(NEW_OPREATE ThreadWorkProcessor(std::bind(&DriverPoolEventProcessor::data_deal_step_thread_func,this)), m_priority);
            }
        }
    }

private:
    std::atomic_int64_t m_need_deal_num;
    std::atomic_int64_t m_data_deal_index;
    std::atomic_int64_t m_data_deal_index_finished;
    TaskThreadPool::ThreadPool * m_pWorkerThreadPool;
    stdutils::OriMutexLock m_driver_queues_mutex;
#ifdef USING_VECTOR_BUFFER
    std::vector<T> m_driver_queues;
#else
    std::list<T> m_driver_queues;
#endif
    std::atomic_bool m_bdeal_next_step;
    int m_priority;
    int m_max_workers;
    std::atomic_int m_active_workers;
    std::atomic_uint64_t m_event_batch_generation;
    std::atomic_uint64_t m_event_completion_generation;
    std::atomic_uint64_t m_finished_active_stall_since_ms;

    std::atomic_uint64_t m_begin_step_timestamp;
    std::atomic_uint64_t m_end_step_timestamp;
    deal_event_func_callback m_deal_timer_driver_func_callback;
    deal_event_refresh_event_callback m_deal_step_refresh_event_callback;

    E_EVENT_DEAL_LEVEL m_e_event_deal_level;
    std::atomic_bool m_event_batch_cancelled;
};


template<typename T>
class tagDataCircularBuffer
{
public:
    explicit tagDataCircularBuffer(UINT32 iCircularBufferLen)
        :iDataBufferLen(iCircularBufferLen)
    {
        try
        {
            pDataBuffer = new T[iDataBufferLen];
        }
        catch (...)
        {
            pDataBuffer = nullptr;
        }
        reset();
    };
    ~tagDataCircularBuffer()
    {
        if (pDataBuffer != nullptr)
        {
            delete []pDataBuffer;
            pDataBuffer = nullptr;
        }
        reset();
    };


    UINT32 PushBack(const T *const pParam, const UINT32& iLen, UINT32 *pDroppedExistingLen = nullptr)
    {
        if (pParam == nullptr || iLen<=0)
        {
            return 0;
        }

        if(iDataBufferLen <= 1)
        {
            return 0;
        }

        const UINT32 effectiveCapacity = iDataBufferLen - 1;
        UINT32 writeLen = iLen;
        const T *writePtr = pParam;
        UINT32 droppedExistingLen = 0;
        {
            stdutils::OriMutexLocker locker(&m_mutexData);
            if(writeLen > effectiveCapacity)
            {
                writePtr += (writeLen - effectiveCapacity);
                writeLen = effectiveCapacity;
            }

            UINT32 iReadyDataLen = (iDataBufferLen + iDataBufferWriteIndex - (iDataBufferReadIndex+1)) % iDataBufferLen;
            if(iReadyDataLen + writeLen > effectiveCapacity)
            {
                droppedExistingLen = iReadyDataLen + writeLen - effectiveCapacity;
                iDataBufferReadIndex += droppedExistingLen;
                iDataBufferReadIndex %= iDataBufferLen;
            }

            if (iDataBufferWriteIndex+writeLen <= iDataBufferLen)
            {
                //正向添加
                memcpy((BYTE*)(pDataBuffer+iDataBufferWriteIndex), (BYTE*)writePtr, sizeof(T)*writeLen);
            }
            else
            {
                //尾添加
                memcpy((BYTE*)(pDataBuffer+iDataBufferWriteIndex),
                       (BYTE*)writePtr,
                       sizeof(T) * (iDataBufferLen - iDataBufferWriteIndex));
                //首添加
                memcpy((BYTE*)pDataBuffer,
                       (BYTE*)(writePtr + (iDataBufferLen - iDataBufferWriteIndex)),
                       sizeof(T) * (writeLen - (iDataBufferLen - iDataBufferWriteIndex)));
            }
            iDataBufferWriteIndex += writeLen;
            iDataBufferWriteIndex %= iDataBufferLen;
        }

        if(pDroppedExistingLen)
        {
            *pDroppedExistingLen = droppedExistingLen;
        }

        return writeLen;
    };

    UINT32 getDealItemCount()
    {
        UINT32 iReadyDataLen = 0;
        stdutils::OriMutexLocker locker(&m_mutexData);
        // 获取数据长度
        iReadyDataLen = (iDataBufferLen + iDataBufferWriteIndex - (iDataBufferReadIndex+1)) % iDataBufferLen;
//        std::cout<<"************************* "<< iReadyDataLen <<" *************************\n";
        return iReadyDataLen;
    }

    bool PopAll(T *const pParam, UINT32 &iParamLen)
    {
        if (pParam == nullptr || iParamLen == 0)
        {
            return false;
        }
        UINT32 iDealLen = iDataBufferLen / 2; // 最大处理长度
        UINT32 iReadyDataLen = getDealItemCount();
        if (iReadyDataLen<=0)
        {
            // 数据不够
            return false;
        }

        iDealLen = iReadyDataLen < iDealLen ? iReadyDataLen : iDealLen;

        iDealLen = iParamLen < iDealLen ? iParamLen : iDealLen;

        iParamLen = 0;

        {
            stdutils::OriMutexLocker locker(&m_mutexData);

            if ((iDataBufferReadIndex+1 + iDealLen) <= iDataBufferLen)
            {
                //正向提取
                memcpy((BYTE*)(pParam+iParamLen), (BYTE*)(pDataBuffer+(iDataBufferReadIndex+1)), sizeof(T) * iDealLen);
                iParamLen += iDealLen;
            }
            else
            {
                //尾部提取
                memcpy((BYTE*)(pParam+iParamLen),
                       (BYTE*)(pDataBuffer+(iDataBufferReadIndex+1)),
                       sizeof(T) * (iDataBufferLen-(iDataBufferReadIndex+1)));
                iParamLen += iDataBufferLen - (iDataBufferReadIndex+1);

                //首部提取
                memcpy((BYTE*)(pParam+iParamLen),
                       (BYTE*)pDataBuffer,
                       sizeof(T) * (iDealLen-(iDataBufferLen-(iDataBufferReadIndex+1))));
                iParamLen += iDealLen-(iDataBufferLen-(iDataBufferReadIndex+1));
            }
            iDataBufferReadIndex += iDealLen;
            iDataBufferReadIndex %= iDataBufferLen;
        }
        return true;
    };


    T* PopFront()
    {
        T* pDataPtr = nullptr;
        UINT32 iDealLen = 1;
        UINT32 iReadyDataLen = getDealItemCount();
        if (iReadyDataLen<=0)
        {
            // 数据不够
            return pDataPtr;
        }
        else
        {
            stdutils::OriMutexLocker locker(&m_mutexData);
            if ((iDataBufferReadIndex+1 + iDealLen) <= iDataBufferLen)
            {
                //正向提取
                pDataPtr = pDataBuffer+(iDataBufferReadIndex+1);
            }
            else
            {
                //首部提取
                pDataPtr = pDataBuffer;
            }
            iDataBufferReadIndex += iDealLen;
            iDataBufferReadIndex %= iDataBufferLen;
        }
        return pDataPtr;
    };

    void reset()
    {
        iDataBufferReadIndex = 0;
        iDataBufferWriteIndex = 1;
    };
    bool isEmpty()
    {
        UINT32 iReadyDataLen = getDealItemCount();
        return (iReadyDataLen<=0) ? true : false;
    };
private:

    T *pDataBuffer;
    const UINT32 iDataBufferLen;
    UINT32 iDataBufferReadIndex;
    UINT32 iDataBufferWriteIndex;
    stdutils::OriMutexLock m_mutexData;
};


#define USING_CIRCULAR_BUFFER (50000)

template<typename T>
class DriverPoolSecondaryEventProcessor
{
public:
    typedef std::function<void (const T &)> deal_event_func_callback;

    DriverPoolSecondaryEventProcessor(const E_EVENT_DEAL_LEVEL& e_event_deal_level, const std::string& poolname, UINT32 usingThreads = 1, int priority = QThread::TimeCriticalPriority)
        :m_need_deal_num(0)
        ,m_data_deal_index_finished(0)
        ,m_pWorkerThreadPool(nullptr)
        ,m_priority(priority)
        ,m_max_workers((usingThreads > 0) ? static_cast<int>(usingThreads) : 1)
        ,m_active_workers(0)
        ,m_deal_timer_driver_func_callback(nullptr)
        ,m_deal_step_refresh_event_callback(nullptr)
        ,m_e_event_deal_level(e_event_deal_level)
        ,m_event_batch_cancelled(false)
    {
        m_pWorkerThreadPool = new TaskThreadPool::ThreadPool(usingThreads, m_priority);

#ifdef USING_CIRCULAR_BUFFER
        m_driver_queues = new tagDataCircularBuffer<T>(USING_CIRCULAR_BUFFER);
#endif

    };

    void set_deal_event_func_callback(deal_event_func_callback _deal_timer_driver_func_callback,
                                      deal_event_refresh_event_callback _deal_step_refresh_event_callback)
    {
        m_deal_timer_driver_func_callback = std::move(_deal_timer_driver_func_callback);
        m_deal_step_refresh_event_callback = std::move(_deal_step_refresh_event_callback);
    };


    ~DriverPoolSecondaryEventProcessor()
    {
        if(m_pWorkerThreadPool != nullptr)
        {
            delete m_pWorkerThreadPool;
        }
#ifdef USING_CIRCULAR_BUFFER
        if(m_driver_queues != nullptr)
        {
            delete m_driver_queues;
            m_driver_queues = nullptr;
        }
#endif
    };

    void reset_deal_queue_to_start()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        std::cout<<"------------------------------ event generate by event deal finished  "<< m_data_deal_index_finished <<" "<<m_need_deal_num<<" \n";
        m_need_deal_num = 0;
        m_data_deal_index_finished = 0;
        m_event_batch_cancelled.store(false);
        m_pWorkerThreadPool->reset_task_queue_to_start();
#ifdef USING_CIRCULAR_BUFFER
        if(m_driver_queues)
        {
            m_driver_queues->reset();
        }
#else
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues.clear();
        }
#endif
    };

    void appendDriver(std::vector<T>&& eventdata)
    {
        size_t isize =  eventdata.size();
#ifdef USING_CIRCULAR_BUFFER
        UINT32 acceptedSize = 0;
        UINT32 droppedExistingSize = 0;
        if(m_driver_queues)
        {
            acceptedSize = m_driver_queues->PushBack(eventdata.data(), isize, &droppedExistingSize);
            m_need_deal_num += acceptedSize;
            if(droppedExistingSize > 0)
            {
                m_data_deal_index_finished.fetch_add(droppedExistingSize);
            }
        }
        if(acceptedSize == 0)
        {
            return;
        }
#else
        for(int i = 0; i < isize; i++)
        {
            {
                stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
                eventdata[i]._data_index = m_need_deal_num;
                m_driver_queues.push_back(std::move(eventdata[i]));
                m_need_deal_num++;
            }
        }
#endif
        try_schedule_workers();

    };

    void discard_pending_events()
    {
        EASY_FUNCTION(profiler::colors::Blue)
        m_event_batch_cancelled.store(true);
        if(m_pWorkerThreadPool)
        {
            m_pWorkerThreadPool->reset_task_queue_to_start();
        }

#ifdef USING_CIRCULAR_BUFFER
        if(m_driver_queues)
        {
            m_driver_queues->reset();
        }
#else
        {
            stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
            m_driver_queues.clear();
        }
#endif
        m_need_deal_num = 0;
        m_data_deal_index_finished = 0;
    };

    bool isDealEventRunning()
    {
        return (m_need_deal_num != 0 && m_data_deal_index_finished != 0) ? true : false;
    };

    bool isDealEventFinished()
    {
        if(m_event_batch_cancelled.load())
        {
            return true;
        }

        bool bEndFinished = false;

#ifdef USING_CIRCULAR_BUFFER
        if(m_need_deal_num == m_data_deal_index_finished && m_driver_queues && m_driver_queues->isEmpty() && m_pWorkerThreadPool->isTaskQueueEmpty())
        {
            bEndFinished = true;
        }
#else
        stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
        if(m_need_deal_num == m_data_deal_index && m_driver_queues.empty() && m_pWorkerThreadPool->isTaskQueueEmpty())
        {
            bEndFinished = true;
        }
#endif

        return bEndFinished;
    };

private:
    void data_deal_step_thread_func()
    {
        for(;;)
        {
            if(m_event_batch_cancelled.load())
            {
                if(try_reuse_worker_or_exit())
                {
                    return;
                }
                continue;
            }

#ifdef USING_CIRCULAR_BUFFER
            T item;
            T* itemPtr = m_driver_queues->PopFront();
            if(!itemPtr)
            {
                if(try_reuse_worker_or_exit())
                {
                    return;
                }
                continue;
            }

            item = *itemPtr;
            if(m_event_batch_cancelled.load())
            {
                m_data_deal_index_finished++;
                continue;
            }

            this->m_deal_timer_driver_func_callback(item);
            m_data_deal_index_finished++;
#else
            T item;
            bool bDeal = false;
            {
                stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
                if(!m_driver_queues.empty())
                {
                    item = std::move(m_driver_queues.front());
                    m_driver_queues.pop_front();
                    bDeal = true;
                }
            }

            if(!bDeal)
            {
                if(try_reuse_worker_or_exit())
                {
                    return;
                }
                continue;
            }

            if(m_event_batch_cancelled.load())
            {
                m_data_deal_index++;
                continue;
            }

            this->m_deal_timer_driver_func_callback(item);
            m_data_deal_index++;
#endif
            this->deal_check_finished_event();
        }
    };

    void deal_check_finished_event()
    {
        bool bEndFinished = isDealEventFinished();
        if(bEndFinished)
        {
            if(m_deal_step_refresh_event_callback)
            {
                m_deal_step_refresh_event_callback(m_e_event_deal_level);
            }
        }
    };

    bool has_pending_driver()
    {
#ifdef USING_CIRCULAR_BUFFER
        return m_driver_queues && !m_driver_queues->isEmpty();
#else
        stdutils::OriMutexLocker locker(&m_driver_queues_mutex);
        return !m_driver_queues.empty();
#endif
    }

    bool try_reuse_worker_or_exit()
    {
        this->deal_check_finished_event();

        int prev = m_active_workers.fetch_sub(1);
        if(prev <= 0)
        {
            m_active_workers.store(0);
        }

        if(!has_pending_driver())
        {
            return true;
        }

        int active = m_active_workers.load();
        while(active < m_max_workers)
        {
            if(m_active_workers.compare_exchange_weak(active, active + 1))
            {
                return false;
            }
        }
        return true;
    }

    void try_schedule_workers()
    {
        if(!m_pWorkerThreadPool)
        {
            return;
        }

        int active = m_active_workers.load();
        while(active < m_max_workers)
        {
            if(m_active_workers.compare_exchange_weak(active, active + 1))
            {
                m_pWorkerThreadPool->enqueue_task(NEW_OPREATE ThreadWorkProcessor(std::bind(&DriverPoolSecondaryEventProcessor::data_deal_step_thread_func,this)), m_priority);
            }
        }
    }

private:
    std::atomic_int64_t m_need_deal_num;
    std::atomic_int64_t m_data_deal_index_finished;
    TaskThreadPool::ThreadPool * m_pWorkerThreadPool;
    int m_priority;
    int m_max_workers;
    std::atomic_int m_active_workers;

#ifdef USING_CIRCULAR_BUFFER
    tagDataCircularBuffer<T>* m_driver_queues;
#else
    stdutils::OriMutexLock m_driver_queues_mutex;
    std::list<T> m_driver_queues;
#endif

    deal_event_func_callback m_deal_timer_driver_func_callback;
    deal_event_refresh_event_callback m_deal_step_refresh_event_callback;

    E_EVENT_DEAL_LEVEL m_e_event_deal_level;
    std::atomic_bool m_event_batch_cancelled;
};
};

#endif
