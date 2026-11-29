#ifndef GAEACTOR_UTIILS_TASKTHREAD_POOL_H
#define GAEACTOR_UTIILS_TASKTHREAD_POOL_H

#include <queue>
#include <future>
#include <atomic>
#include <QThread>
#include "src/OriginalMutex.h"


#define USING_DRIVERPOOLPROCESSOR_THREAD_POOL

#ifndef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
#include "./src/OriginalThread.h"
#endif

//#define USING_QTHREADPOOL

#ifdef USING_QTHREADPOOL
#include <QThreadPool>
#include <QRunnable>
#include<QObject>
#include "head_define.h"

#include "gaeactor_utils_global.h"

#ifdef WIN32 //Windows
#include <winsock2.h>
#include <Windows.h>
#include <sysinfoapi.h>
#else
#include <stdio.h>
#include <unistd.h>
#endif
#else

#ifdef WIN32
//#include <winsock2.h>
#include <Windows.h>
#else
#include <pthread.h>
#endif

#endif

namespace threadpoolutils {

//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）
typedef std::function<void ()> deal_work_func_callback;

#ifdef USING_QTHREADPOOL
class GAEACTOR_UTILS_EXPORT ThreadWorkProcessor: public QRunnable
{
public:
    ThreadWorkProcessor(deal_work_func_callback _pCallbackfunc)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
    {
        //m_processorNum++;
    }
    virtual ~ThreadWorkProcessor(){}

    virtual void run() override
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc();
        }
    }

private:
    deal_work_func_callback m_pCallbackfunc;
};

#define NEW_OPREATE new

namespace TaskThreadPool
{
class GAEACTOR_UTILS_EXPORT ThreadPool:public QObject
{
    Q_OBJECT
public:
    ThreadPool(int maxthread,int priority, QObject* parent = nullptr);
    virtual ~ThreadPool();

    template<class T>
    auto enqueue_task(T* f,int priority = QThread::HighestPriority)
    {
        f->setAutoDelete(true);
#if 0  //采用全局线程�?
        QThreadPool::globalInstance()->start(pThreadTaskProcessor);
#else
        m_threadPool->start(f,priority);
#endif
    };

    //获取线程池中活跃线程�?
    int getTaskCount() const;

    bool isTaskQueueEmpty();


private:
    QThreadPool* m_threadPool;
    std::atomic<unsigned int> m_runningTaskNum;

    UINT32 m_usingThreads;

};
}


#else
#define NEW_OPREATE

class ThreadWorkProcessor
{
public:
    ThreadWorkProcessor(deal_work_func_callback _pCallbackfunc)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
    {
        //m_processorNum++;
    }
    virtual ~ThreadWorkProcessor(){}

    void operator()()
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc();
        }
    }

private:
    deal_work_func_callback m_pCallbackfunc;
};

namespace TaskThreadPool
{

class ThreadPool
{
public:
    ThreadPool(size_t threads,int priority);
    template<class F, class... Args>
    auto enqueue_task(F&& f,int priority, Args&&... args)
        -> std::future<typename std::result_of<F(Args...)>::type>;
    ~ThreadPool();
    int getTaskCount();
    bool isTaskQueueEmpty();
    void task_notify_one();
    void task_notify_all();
    void reset_task_queue_to_start();
private:
    // need to keep track of threads so we can join them
    std::vector< std::thread > workers;
    // the task queue
    std::queue< std::function<void()> > tasks;

    // synchronization
    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
    int priority;
};


// the constructor just launches some amount of workers
inline ThreadPool::ThreadPool(size_t threads,int _priority)
    :   stop(false),
    priority(_priority)
{
    for(size_t i = 0;i<threads;++i)
    {
        workers.emplace_back([this]{
#ifdef WIN32
            int nPriority = THREAD_PRIORITY_HIGHEST;
            switch(priority)
            {
            case QThread::IdlePriority: nPriority = THREAD_PRIORITY_IDLE; break;
            case QThread::LowestPriority: nPriority = THREAD_PRIORITY_LOWEST; break;
            case QThread::LowPriority: nPriority = THREAD_PRIORITY_BELOW_NORMAL; break;
            case QThread::NormalPriority: nPriority = THREAD_PRIORITY_NORMAL; break;
            case QThread::HighPriority: nPriority = THREAD_PRIORITY_ABOVE_NORMAL;break;
            case QThread::HighestPriority: nPriority = THREAD_PRIORITY_HIGHEST;break;
            case QThread::TimeCriticalPriority: nPriority = THREAD_PRIORITY_TIME_CRITICAL;break;
            case QThread::InheritPriority: nPriority = THREAD_PRIORITY_HIGHEST; break;
            default:break;
            }
            SetThreadPriority(GetCurrentThread(), nPriority);
#else
            // Keep Linux worker threads on default scheduler to avoid starving IO/HTTP threads in containers.
#endif
            for(;;)
            {
                std::function<void()> task;

                {
                    std::unique_lock<std::mutex> lock(this->queue_mutex);
                    this->condition.wait(lock,
                                         [this]{ return this->stop || !this->tasks.empty(); });
                    if(this->stop && this->tasks.empty())
                        return;
                    task = std::move(this->tasks.front());
                    this->tasks.pop();
                }

                task();
            }
        });
    }
}

// add new work item to the pool
template<class F, class... Args>
auto ThreadPool::enqueue_task(F&& f,int priority, Args&&... args)
    -> std::future<typename std::result_of<F(Args...)>::type>
{
    using return_type = typename std::result_of<F(Args...)>::type;

    auto task = std::make_shared< std::packaged_task<return_type()> >(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

    std::future<return_type> res = task->get_future();
    {
        std::unique_lock<std::mutex> lock(queue_mutex);

        // don't allow enqueueing after stopping the pool
        if(stop)
        {
            throw std::runtime_error("enqueue on stopped ThreadPool");
        }
        tasks.emplace([task](){ (*task)(); });
    }
    condition.notify_one();
    return res;
}

// the destructor joins all threads
inline ThreadPool::~ThreadPool()
{
    {
        std::unique_lock<std::mutex> lock(queue_mutex);
        stop = true;
    }
    condition.notify_all();
    for(std::thread &worker: workers)
    {
        worker.join();
    }
}


//获取线程池中活跃线程�?
inline int ThreadPool::getTaskCount()
{
    std::unique_lock<std::mutex> lock(queue_mutex);
    return tasks.size();
}


inline bool ThreadPool::isTaskQueueEmpty()
{
    return getTaskCount() == 0 ? true:false;
}


inline void ThreadPool::reset_task_queue_to_start()
{
    std::unique_lock<std::mutex> lock(queue_mutex);
    if(this->stop && this->tasks.empty())
    {
        return;
    }
    while(!this->tasks.empty())
    {
        this->tasks.pop();
    }
}


inline void ThreadPool::task_notify_one()
{
    condition.notify_one();
}

inline void ThreadPool::task_notify_all()
{
    condition.notify_all();
}

}
#endif



template<typename T>
class ThreadPoolProcessor
{
public:
    typedef std::function<void (T &&)> deal_event_func_callback;
    ThreadPoolProcessor(const std::string& poolname, UINT32 usingThreads = 1, int priority = QThread::HighPriority)
        :m_poolname(poolname),
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
        m_pWorkerThreadPool(nullptr)
#else
        m_hDataDealThread(nullptr)
#endif
        ,m_deal_event_func_callback(nullptr)
        ,m_cancel_deal_event_func_callback(nullptr)
        ,m_priority(priority)
        ,m_max_workers((usingThreads > 0) ? static_cast<int>(usingThreads) : 1)
        ,m_active_workers(0)
    {
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
        m_pWorkerThreadPool = new TaskThreadPool::ThreadPool(usingThreads,priority);
#else

#ifdef _MSC_VER
        m_hDataDealThread = new stdutils::OriThread(std::bind(&ThreadPoolProcessor::data_deal_thread_func,this,std::placeholders::_1),\
                                                    nullptr,\
                                                    THREAD_PRIORITY_TIME_CRITICAL);
#else
        m_hDataDealThread = new stdutils::OriThread(std::bind(&ThreadPoolProcessor::data_deal_thread_func,this,std::placeholders::_1),\
                                                    nullptr,\
                                                    99);
#endif
        m_hDataDealThread->start();
#endif
    };

    ~ThreadPoolProcessor()
    {
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
        if(m_pWorkerThreadPool != nullptr)
        {
            delete m_pWorkerThreadPool;
        }
#else
        m_dealfullCond.wakeAll();
        //清理DataDealThread

        if (m_hDataDealThread != nullptr)
        {
            delete m_hDataDealThread;
            m_hDataDealThread = nullptr;
        }
#endif
    };

    void set_deal_event_func_callback(deal_event_func_callback _deal_event_func_callback)
    {
        m_deal_event_func_callback = std::move(_deal_event_func_callback);
    };

    void set_cancel_deal_event_func_callback(deal_event_func_callback _deal_event_func_callback)
    {
        m_cancel_deal_event_func_callback = std::move(_deal_event_func_callback);
    };

    void dealWake()
    {
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
        if(m_pWorkerThreadPool)
        {
            m_pWorkerThreadPool->enqueue_task(NEW_OPREATE ThreadWorkProcessor(std::bind(&ThreadPoolProcessor::data_deal_thread_func,this)),m_priority);
        }
#else
        m_dealfullCond.wakeAll();
#endif
    };

    void appendEvent(T && eventdata)
    {
        {
            stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
            m_event_queue_high_priority.push(std::move(eventdata));
        }

        int active = m_active_workers.load();
        while (active < m_max_workers)
        {
            if (m_active_workers.compare_exchange_weak(active, active + 1))
            {
                dealWake();
                break;
            }
        }
    };

    bool isDealEventEmpty()
    {
        bool bEmpty = false;
        {
            stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
            if(m_event_queue_high_priority.empty() && (m_active_workers.load() == 0) && m_pWorkerThreadPool->isTaskQueueEmpty())
            {
                bEmpty = true;
            }
        }
        return bEmpty;
    };
    void clearEvents()
    {
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
        if(m_pWorkerThreadPool)
        {
            m_pWorkerThreadPool->reset_task_queue_to_start();
            m_active_workers.store(0);
        }
#else
#endif
        {
            std::queue<T> tmp_event_queue_high_priority;
            {
                stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
                tmp_event_queue_high_priority = std::move(this->m_event_queue_high_priority);
                while(!this->m_event_queue_high_priority.empty())
                {
                    this->m_event_queue_high_priority.pop();
                }
            }
            while(!tmp_event_queue_high_priority.empty())
            {
                T item = tmp_event_queue_high_priority.front();
                if(m_cancel_deal_event_func_callback)
                {
                    m_cancel_deal_event_func_callback(std::move(item));
                }
                tmp_event_queue_high_priority.pop();
            }
        }
    }
private:
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
    void data_deal_thread_func()
    {
        for(;;)
        {
            T item;
            bool bDeal = false;
            {
                stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
                if(!m_event_queue_high_priority.empty())
                {
                    item = std::move(m_event_queue_high_priority.front());
                    m_event_queue_high_priority.pop();
                    bDeal = true;
                }
            }

            if(!bDeal)
            {
                int prev = m_active_workers.fetch_sub(1);
                if (prev <= 0) { m_active_workers.store(0); }

                bool retry = false;
                {
                    stdutils::OriMutexLocker locker2(&m_event_queue_high_priority_mutex);
                    retry = !m_event_queue_high_priority.empty();
                }

                if (retry)
                {
                    retry = false;
                    int active = m_active_workers.load();
                    while (active < m_max_workers)
                    {
                        if (m_active_workers.compare_exchange_weak(active, active + 1))
                        {
                            retry = true;
                            break;
                        }
                    }
                }

                if (retry)
                {
                    continue;
                }
                return;
            }

            if(m_deal_event_func_callback)
            {
                m_deal_event_func_callback(std::move(item));
            }
        }
    };
#else
    void data_deal_thread_func(void *pParam)
    {
        if(is_queue_empty())
        {
            m_dealfullCond.wait(&m_dealmutex);
        }
        deal_high_priority_data();
    };

    bool is_queue_empty()
    {
        bool bEmpty = true;
        {
            stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
            bEmpty &= m_event_queue_high_priority.empty();
        }
        return bEmpty;
    };

    void get_high_priority(std::queue<T> &dataqueue)
    {
        stdutils::OriMutexLocker locker(&m_event_queue_high_priority_mutex);
        if(!m_event_queue_high_priority.empty())
        {
            dataqueue = std::move(m_event_queue_high_priority);
        }
    };

    void deal_high_priority_data()
    {
        std::queue<T> _event_queue_high_priority;
        get_high_priority(_event_queue_high_priority);
        while (!_event_queue_high_priority.empty())
        {
            auto &item = _event_queue_high_priority.front();

            if(m_deal_event_func_callback)
            {
                m_deal_event_func_callback(item);
            }
            _event_queue_high_priority.pop();
        }
    };
#endif
private:
    std::string m_poolname;
#ifdef USING_DRIVERPOOLPROCESSOR_THREAD_POOL
    TaskThreadPool::ThreadPool * m_pWorkerThreadPool;
#else
    stdutils::OriThread* m_hDataDealThread;
    stdutils::OriMutexLock m_dealmutex;
    stdutils::OriWaitCondition m_dealfullCond;
#endif
    stdutils::OriMutexLock m_event_queue_high_priority_mutex;
    std::queue<T> m_event_queue_high_priority;

    deal_event_func_callback m_deal_event_func_callback;

    deal_event_func_callback m_cancel_deal_event_func_callback;

    int m_priority;
    int m_max_workers;
    std::atomic<int> m_active_workers;
};
};
#endif






