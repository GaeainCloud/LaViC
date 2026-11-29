#ifndef ORIGINALMUTEX_H
#define ORIGINALMUTEX_H
#include "../base_define.h"
#include "../gaeactor_utils_global.h"
#include <assert.h>
#define USING_STD_MUTEX

#if __cplusplus < 201103L
    #error "Should use --std=c++11 option for compile."
#ifdef WIN32 //windows 下，纯 C 锁操作的方法
    #define MUTEX CRITICAL_SECTION //利用临界区实现的锁变量
    #define MUTEXINIT(m) InitializeCriticalSection(m)
    #define MUTEXLOCK(m) EnterCriticalSection(m)
    #define MUTEXUNLOCK(m) LeaveCriticalSection(m)
    #define MUTEXDESTROY(m) DeleteCriticalSection(m)
/* non-windows, e.g Linux */
#else // not WIN32 //非 Win 情况下，实现锁操作的方法
    #include <pthread.h>
    #define MUTEX pthread_mutex_t //使用 Linux/Unix 下线程锁实现
    #define MUTEXINIT(m) pthread_mutex_init(m, NULL); //TODO: check error
    #define MUTEXLOCK(m) pthread_mutex_lock(m);
    #define MUTEXUNLOCK(m) pthread_mutex_unlock(m);
    #define MUTEXDESTROY(m) pthread_mutex_destroy(m);
#endif

#else
#ifdef USING_STD_MUTEX
    #include <mutex>
    #include <condition_variable>
    #define MUTEX std::mutex
    #define MUTEXLOCK(m) m.lock();
    #define MUTEXUNLOCK(m) m.unlock();
#else
    #include <pthread.h>
    #define MUTEX pthread_mutex_t //使用 Linux/Unix 下线程锁实现
    #define MUTEXINIT(m) pthread_mutex_init(m, NULL); //TODO: check error
    #define MUTEXLOCK(m) pthread_mutex_lock(m);
    #define MUTEXUNLOCK(m) pthread_mutex_unlock(m);
    #define MUTEXDESTROY(m) pthread_mutex_destroy(m);
#endif
#endif

#define ULONG_MAX_     0xffffffffUL  // maximum unsigned long value
namespace stdutils
{
class GAEACTOR_UTILS_EXPORT OriMutexLock
{
public:
    OriMutexLock(void);
    ~OriMutexLock(void);
public:
    void lock();
    void unlock();
    MUTEX& Lock();
private:
    MUTEX m_Lock;
};

class GAEACTOR_UTILS_EXPORT OriMutexLocker
{
public:
    inline explicit OriMutexLocker(OriMutexLock *Lock)
    {
        if(Lock == nullptr)
        {
           assert(0);
        }
        m_Lock = Lock;
        m_Lock->lock();
    }
    inline ~OriMutexLocker(void)
    {
        m_Lock->unlock();
    }
private:
    OriMutexLock *m_Lock;
};


class GAEACTOR_UTILS_EXPORT OriWaitCondition
{
public:
    OriWaitCondition();
    ~OriWaitCondition();
    bool wait(OriMutexLock *lockedMutex, unsigned long nWaitMSeond = ULONG_MAX_);
    void notify_one();
    void notify_all();
    void wakeOne();
    void wakeAll();
private:
#ifdef USING_STD_MUTEX
    std::condition_variable m_cvCond;
#else
    pthread_condattr_t m_condattr;
    pthread_cond_t m_cond;
#endif
};
}
#endif
