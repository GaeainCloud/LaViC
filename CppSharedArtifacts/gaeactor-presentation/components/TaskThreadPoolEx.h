#ifndef TASKTHREAD_POOL_EX_H
#define TASKTHREAD_POOL_EX_H

#include "head_define.h"
#include "TaskThreadPool.h"
#include "gaeactor_presentation_global.h"


struct tagEventProcessItem
{
};
class  BaseDataDriver;

#ifdef USING_QTHREADPOOL
#else
#endif
namespace threadpoolutils {
//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）

//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）
typedef std::function<void (const tagEventProcessItem&)> deal_eventdata_func_callback;
//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）
typedef std::function<void (void *pObject, const QString &patternsig,UINT64 agentid)> deal_runtimedata_patternsig_func_callback;

//线程任务回调（考虑参数可能会过多，使用时可添加结构体声明）
typedef std::function<void ()> deal_work_func_callback;



#ifdef USING_QTHREADPOOL


//任务模板
template<typename T>
class ThreadEventTaskProcessor: public QRunnable
{
public:
    ThreadEventTaskProcessor(deal_eventdata_func_callback _pCallbackfunc,
                             T&& param1 = T())
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_param1(std::move(param1))
    {
        //m_processorNum++;
    }
    virtual ~ThreadEventTaskProcessor(){}
    virtual void run() override
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(m_param1);
        }
    }
private:
    deal_eventdata_func_callback m_pCallbackfunc;
    T m_param1;
};



//任务模板
class ThreadRuntimeTaskProcessor_patternsig: public QRunnable
{
public:
    ThreadRuntimeTaskProcessor_patternsig(deal_runtimedata_patternsig_func_callback _pCallbackfunc,
                                          const QString &patternsig,
                                          UINT64&& agentid)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_patternsig(patternsig)
        ,m_agentid(std::move(agentid))
    {
        //m_processorNum++;
    }
    virtual ~ThreadRuntimeTaskProcessor_patternsig(){}
    virtual void run() override
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(nullptr,m_patternsig, m_agentid);
        }
    }
private:
    deal_runtimedata_patternsig_func_callback m_pCallbackfunc;
    QString m_patternsig;
    UINT64 m_agentid;
};



#else


//任务模板
template<typename T>
class GAEACTOR_PRESENTATION_EXPORT ThreadEventTaskProcessor
{
public:
    ThreadEventTaskProcessor(deal_eventdata_func_callback _pCallbackfunc,
                             T&& param1 = T())
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_param1(std::move(param1))
    {
        //m_processorNum++;
    }
    virtual ~ThreadEventTaskProcessor(){}

    void operator()()
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(m_param1);
        }
    }
private:
    deal_eventdata_func_callback m_pCallbackfunc;
    T m_param1;
};




//任务模板
class GAEACTOR_PRESENTATION_EXPORT ThreadRuntimeTaskProcessor_patternsig
{
public:
    ThreadRuntimeTaskProcessor_patternsig(deal_runtimedata_patternsig_func_callback _pCallbackfunc,
                                          const QString &patternsig,
                                          UINT64&& agentid)
        :m_pCallbackfunc(std::move(_pCallbackfunc))
        ,m_patternsig(patternsig)
        ,m_agentid(std::move(agentid))
    {
        //m_processorNum++;
    }
    virtual ~ThreadRuntimeTaskProcessor_patternsig(){}
    void operator()()
    {
        if(m_pCallbackfunc)
        {
            m_pCallbackfunc(nullptr,m_patternsig, m_agentid);
        }
    }
    static int getProcessorNum(){return 0;}
private:
    deal_runtimedata_patternsig_func_callback m_pCallbackfunc;
    QString m_patternsig;
    UINT64 m_agentid;
};

#endif
};


#endif
