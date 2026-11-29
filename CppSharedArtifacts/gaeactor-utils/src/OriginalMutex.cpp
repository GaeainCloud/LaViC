#include "src/OriginalMutex.h"
namespace stdutils
{
OriMutexLock::OriMutexLock()
{
#if __cplusplus < 201103L
    MUTEXINIT(&m_Lock)
#else
#ifdef USING_STD_MUTEX

#else
    MUTEXINIT(&m_Lock)
//    m_Lock = PTHREAD_MUTEX_INITIALIZER;
#endif
#endif
}

OriMutexLock::~OriMutexLock()
{
#if __cplusplus < 201103L
    MUTEXDESTROY(&m_Lock)
#else
#ifdef USING_STD_MUTEX
#else
    MUTEXDESTROY(&m_Lock)
#endif
#endif
}

void OriMutexLock::lock()
{
#if __cplusplus < 201103L
    MUTEXLOCK(&m_Lock)
#else
#ifdef USING_STD_MUTEX
    MUTEXLOCK(m_Lock)
#else
    MUTEXLOCK(&m_Lock)
#endif
#endif
}

void OriMutexLock::unlock()
{
#if __cplusplus < 201103L
    MUTEXUNLOCK(&m_Lock);
#else
#ifdef USING_STD_MUTEX
    MUTEXUNLOCK(m_Lock)
#else
    MUTEXUNLOCK(&m_Lock)
#endif
#endif
}

MUTEX &OriMutexLock::Lock()
{
    return m_Lock;
}

OriWaitCondition::OriWaitCondition()
{
#ifdef USING_STD_MUTEX
#else
#if 0
    m_cond = PTHREAD_COND_INITIALIZER;
#else
    pthread_condattr_init(&m_condattr);
    pthread_condattr_setclock(&m_condattr,CLOCK_MONOTONIC);
    pthread_cond_init(&m_cond, &m_condattr);
#endif
#endif

}

OriWaitCondition::~OriWaitCondition()
{
#ifdef USING_STD_MUTEX
    m_cvCond.notify_all();
#else
    pthread_cond_destroy(&m_cond);
#endif

}

bool OriWaitCondition::wait(OriMutexLock *lockedMutex, unsigned long nWaitMSeond)
{
#ifdef USING_STD_MUTEX
    std::unique_lock<std::mutex> lock(lockedMutex->Lock());
    if (nWaitMSeond == ULONG_MAX_)
    {
        m_cvCond.wait(lock);
    }
    else if (nWaitMSeond > 0)
    {
        m_cvCond.wait_for(lock, std::chrono::milliseconds(nWaitMSeond));
    }
#else
    if (nWaitMSeond == ULONG_MAX_)
    {
        pthread_cond_wait(&m_cond, &lockedMutex->Lock());
    }
    else if (nWaitMSeond > 0)
    {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC,&ts);
        ts.tv_nsec += nWaitMSeond;
        pthread_cond_timedwait(&m_cond, &lockedMutex->Lock(),&ts);
    }
#endif
    return true;
}

void OriWaitCondition::notify_one()
{
#ifdef USING_STD_MUTEX
    m_cvCond.notify_one();
#else
    pthread_cond_signal(&m_cond);
#endif

}

void OriWaitCondition::notify_all()
{
#ifdef USING_STD_MUTEX
    m_cvCond.notify_all();
#else
    pthread_cond_broadcast(&m_cond);
#endif
}

void OriWaitCondition::wakeOne()
{
    notify_one();
}

void OriWaitCondition::wakeAll()
{
    notify_all();
}
}


