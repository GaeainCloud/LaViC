#include "OriginalThread.h"
#include "OriginalDateTime.h"
#define THREAD_EXIT_MAX_TIME (3000)
namespace stdutils
{
#ifdef WIN32
OriThread::OriThread(thread_callback_func pCallback, void *_pParam,int nPriority/* = THREAD_PRIORITY_HIGHEST*/)
    :m_pCallback(std::move(pCallback))
    ,m_pParam(_pParam)
{
    m_bStop.store(true);
    m_bRunning.store(true);

    m_thread = ::CreateThread(nullptr, 0,  (LPTHREAD_START_ROUTINE)thread_run_func, this, 0, &m_threadid);
    if (m_thread == nullptr || !::SetThreadPriority(m_thread, nPriority))
    {
        return;
    }
}

OriThread::~OriThread()
{
    quit();
    join();
}

void OriThread::start()
{
    m_bStop.store(false);
}

void OriThread::stop()
{
    m_bStop.store(true);
}

void OriThread::join()
{
    //Wait for thread execution to finish
    if (m_thread)
    {
        if (WAIT_OBJECT_0 != ::WaitForSingleObject(m_thread, THREAD_EXIT_MAX_TIME))
        {
            DWORD dwExitCode = 0;
            if (::GetExitCodeThread(m_thread, &dwExitCode))
            {
                if (dwExitCode == STILL_ACTIVE)
                {
                    ::TerminateThread(m_thread, dwExitCode);
                }
            }
        }
        //::WaitForSingleObject(m_thread, THREAD_EXIT_MAX_TIME);
        ::CloseHandle(m_thread);
        m_thread = 0;
    }
}

void OriThread::close()
{
    if(m_thread)
    {
        CloseHandle(m_thread);
        m_thread     =   0;
    }
}

void OriThread::quit()
{
    m_bStop.store(true);
    m_bRunning.store(false);
}


unsigned long OriThread::thread_run_func(void *pVoid)
{
    OriThread* pThis   =   (OriThread*)pVoid;
    if (pThis)
    {
        pThis->thrad_func_loop();
    }
    return  0;

}

void OriThread::thrad_func_loop()
{
    while (m_bRunning.load())
    {
        if(!this->m_bStop.load() && this->m_pCallback)
        {
            this->m_pCallback(m_pParam);
        }
        stdutils::OriDateTime::sleep(1);
    }
}

bool OriThread::isRunning() const
{
    return m_bRunning.load();
}

DWORD OriThread::threadid() const
{
    return m_threadid;
}
#else
#include <pthread.h>
OriThread::OriThread(thread_callback_func pCallback, void *_pParam,int nPriority/* = THREAD_PRIORITY_HIGHEST*/)
    :m_pCallback(std::move(pCallback))
    ,m_pParam(_pParam)
{
    m_bStop.store(true);
    m_bRunning.store(true);
    (void)nPriority;

    pthread_attr_t  attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, 1024 * 1024);
    pthread_create(&m_thread,&attr,&OriThread::thread_run_func,this);
    // Keep default Linux scheduler in containers to prevent starving network/IO threads.

}

OriThread::~OriThread()
{
    stop();
}

void OriThread::start()
{
    m_bStop.store(false);
}

void OriThread::stop()
{
    m_bStop.store(true);
}

void OriThread::join()
{
    m_bRunning.store(false);
    //Wait for thread execution to finish
    if (m_thread)
    {
        void*   result  =   0;
        if (pthread_join(m_thread, &result))
        {
            throw "cannot join thread";
        }
        pthread_detach(m_thread);
        m_thread     =   0;
    }
}

void OriThread::close()
{
    if(m_thread)
    {
        pthread_detach(m_thread);
        m_thread     =   0;
    }
}

void OriThread::quit()
{
    m_bStop.store(true);
    m_bRunning.store(false);
}


void* OriThread::thread_run_func(void *pVoid)
{
    OriThread* pThis   =   (OriThread*)pVoid;
    if (pThis)
    {
        pThis->thrad_func_loop();
    }
    return  0;

}

void OriThread::thrad_func_loop()
{
    while (m_bRunning.load())
    {
        if(!this->m_bStop.load() && this->m_pCallback)
        {
            this->m_pCallback(m_pParam);
        }
        stdutils::OriDateTime::sleep(1);
    }
}

bool OriThread::isRunning() const
{
    return m_bRunning.load();
}

THREADID OriThread::threadid() const
{
    return m_threadid;
}
#endif

}




