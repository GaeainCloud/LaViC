/************************************************************************/
/* 跨平台互斥区对象                                                     */
/************************************************************************/
#ifndef CROSS_PLATFORM_CRITICAL_SECTION_H
#define CROSS_PLATFORM_CRITICAL_SECTION_H

#ifdef WIN32
    #include <windows.h>
#elif  QNX
    #include <pthread.h>
#elif  VXWORKS
    #include <vxWorks.h>
    #include <semLib.h>
#endif

#ifdef DEBUG
#include <stdio.h>
#endif // DEBUG

class CCrossPlatformCriticalSection
{
public:
    CCrossPlatformCriticalSection() 
        : m_lockCnt(0)
    {
        //初始化
    #ifdef WIN32
        InitializeCriticalSection(&m_critical);   
    #elif  QNX
        //m_critical = PTHREAD_MUTEX_INITIALIZER;
        //m_critical.count = _NTO_SYNC_NONRECURSIVE;
        //m_critical.owner = _NTO_SYNC_INITIALIZER;
        pthread_mutex_init(&m_critical, NULL);
    #elif  VXWORKS
        m_critical = semBCreate (SEM_Q_PRIORITY, SEM_FULL);
    #endif
    }

    ~CCrossPlatformCriticalSection() {
        //删除互斥对象
    #ifdef WIN32
        DeleteCriticalSection(&m_critical);
    #elif  QNX
        pthread_mutex_destroy(&m_critical);
    #elif  VXWORKS
        semDelete(m_critical);
    #endif
    }

private:
    //禁止拷贝和复制
    CCrossPlatformCriticalSection(const CCrossPlatformCriticalSection & rhs);
    const CCrossPlatformCriticalSection operator = (const CCrossPlatformCriticalSection & rhs);

public:
    //锁
    void Lock() {
    #ifdef WIN32
        EnterCriticalSection(&m_critical);
    #elif  QNX
        pthread_mutex_lock( &m_critical );
    #elif  VXWORKS
        semTake (m_critical, WAIT_FOREVER); 
    #endif

        ++m_lockCnt;
#ifdef DEBUG
        if (m_lockCnt > 1)
        {
            printf("The lock object re entry!\n");
        }
#endif // DEBUG
    }

    //解锁
    void Unlock() {
    #ifdef WIN32
        LeaveCriticalSection(&m_critical);
    #elif  QNX
        pthread_mutex_unlock( &m_critical );
    #elif  VXWORKS
        semGive (m_critical);
    #endif

        --m_lockCnt;
    }

private:
    unsigned int     m_lockCnt;         //现在进入lock的次数计数器，理论上不可能大于1

#ifdef WIN32
    CRITICAL_SECTION m_critical;        //分派对象列表互斥区
#elif  QNX
    pthread_mutex_t  m_critical;        //分派对象列表互斥区 
#elif  VXWORKS
    SEM_ID           m_critical;        //vxworks下的一位信号量    
#endif
};

#endif
