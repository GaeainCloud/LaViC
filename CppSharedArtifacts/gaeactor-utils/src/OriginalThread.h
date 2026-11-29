#ifndef ORIGINALTHREAD_H
#define ORIGINALTHREAD_H
#include "../base_define.h"
#include "../gaeactor_utils_global.h"

#ifdef WIN32 //Windows 下定义
#include <Windows.h>
//线程句柄类型
#define THREAD_HANDLE HANDLE
//线程 ID 类型
#define THREADID unsigned long

//工程中通常需要检测本次开机以来的毫秒数，Windows 和 Linux 不一样，此处予以统一。
#define _GetTimeOfDay GetTickCount
//Windows 下最小睡眠精度，经实测为 10ms
#define MIN_SLEEP 10
#else //Linux 下定义
//线程句柄类型
#define THREAD_HANDLE pthread_t
//线程 ID 类型
#define THREADID unsigned //unused for Posix Threads
//#define Sleep(ms) usleep((__useconds_t)(ms*1000))
//工程中通常需要检测本次开机以来的毫秒数，Windows 和 Linux 不一样，此处予以统一。
unsigned long GetTickCount(void);
#include <sys/time.h>
#define _GetTimeOfDay GetTickCount
//Linux 下没有 Sleep 函数，为了便于统一编程，仿照 Windows 下定义该函数
#define Sleep(ms) usleep(ms*1000)
#define MIN_SLEEP 1
#endif
#include <atomic>
#include <functional>
namespace stdutils
{
#ifdef WIN32
class GAEACTOR_UTILS_EXPORT OriThread
{
public:
    typedef std::function<void (void * )> thread_callback_func;
    OriThread(thread_callback_func pCallback,void * _pParam, int nPriority = THREAD_PRIORITY_HIGHEST);
    ~OriThread(void);
    void start();
    void stop();
    void join();
    void close();
    void quit();
    THREADID threadid() const;
    bool isRunning() const;
protected:
    static  unsigned long    __stdcall thread_run_func(void* pVoid);
    void thrad_func_loop();
private:
    thread_callback_func m_pCallback;
    std::atomic<bool> m_bStop;
    std::atomic<bool> m_bRunning;
    THREAD_HANDLE m_thread;
    void * m_pParam;
    THREADID m_threadid;
};
#else
class GAEACTOR_UTILS_EXPORT OriThread
{
public:
    typedef std::function<void (void * )> thread_callback_func;
    OriThread(thread_callback_func pCallback,void * _pParam, int nPriority = 2);
    ~OriThread(void);
    void start();
    void stop();
    void join();
    void close();
    void quit();
    THREADID threadid() const;
    bool isRunning() const;
protected:
    static  void *thread_run_func(void* pVoid);
    void thrad_func_loop();
private:
    thread_callback_func m_pCallback;
    std::atomic<bool> m_bStop;
    std::atomic<bool> m_bRunning;
    THREAD_HANDLE m_thread;
    void * m_pParam;
    THREADID m_threadid;
};

#endif
}
#endif
