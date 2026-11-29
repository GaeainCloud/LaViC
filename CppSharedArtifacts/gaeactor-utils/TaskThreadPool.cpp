#include "TaskThreadPool.h"


namespace threadpoolutils {
namespace TaskThreadPool
{
#ifdef USING_QTHREADPOOL

ThreadPool::ThreadPool(int maxthread,int priority, QObject* parent /*= nullptr*/)
    :QObject(parent),
    m_usingThreads(5)
{
    m_threadPool = new QThreadPool(this);
#if 0
m_threadPool->setMaxThreadCount((std::thread::hardware_concurrency()>1)?std::thread::hardware_concurrency() : 1);
#else
    m_usingThreads = maxthread;

    m_threadPool->setMaxThreadCount(m_usingThreads);
#endif
}
ThreadPool::~ThreadPool()
{
    if(m_threadPool)
    {
        m_threadPool->clear();
        m_threadPool->waitForDone();
        delete m_threadPool;
        m_threadPool = nullptr;
    }
}


//获取线程池中活跃线程数
int ThreadPool::getTaskCount() const
{
    return m_threadPool->activeThreadCount();
}


bool ThreadPool::isTaskQueueEmpty()
{
    return getTaskCount() == 0 ? true:false;
}


#else
#endif
};
};
