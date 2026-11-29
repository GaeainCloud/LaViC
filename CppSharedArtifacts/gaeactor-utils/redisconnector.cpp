#include "redisconnector.h"
#include <hiredis/hiredis.h>
#include <hiredis/async.h>
#ifdef USING_LIBUV_ASYNC
#include <hiredis/adapters/libuv.h>
#else
#include <event.h>
#include <hiredis/adapters/libevent.h>
#endif
#include "src/OriginalDateTime.h"

struct tagPrivateData
{
    RedisConnector* m_callobj;
    std::string m_cmdstr;

    RedisConnector::ENUM_DATA_OPREATE type;
};


RedisConnector::RedisConnector(ENUM_OPREATE_TYPE _type, const char *ip, unsigned short port, QObject *parent)
    : QObject(parent)
    ,m_pReadThread(nullptr)
    ,m_redisContext(nullptr)
    ,m_redis_async_context(nullptr)
#ifdef USING_LIBUV_ASYNC
    ,m_loop(nullptr)
#else
    ,m_pBase(nullptr)
#endif
    ,m_ipaddress(ip)
    ,m_port(port)
    ,m_type(_type)
    ,m_deal_replydata_callback_func(nullptr)
{
    m_bsync_connected.store(false);
    m_basync_connected.store(false);
    init();
}

void *RedisConnector::execRedisCmd_binary(ENUM_DATA_OPREATE type, const char *format, va_list args)
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        void * reply = nullptr;
        if(m_redisContext && m_bsync_connected.load())
        {
            reply = redisvCommand(m_redisContext, format, args);
            redisReply* r = reinterpret_cast<redisReply*>(reply);
            assert(reply != NULL);
        }
        return reply;
    }
    else
    {
        if(m_redis_async_context || m_basync_connected.load())
        {
            tagPrivateData *privatedata = nullptr;
            {
                stdutils::OriMutexLocker locker(&m_cachemutex);
                auto itor = std::find_if(m_redisAsyncPrivateCache.begin(),
                                         m_redisAsyncPrivateCache.end(),[format](auto &item){
                                             return item.first == format;
                                         });
                if(itor != m_redisAsyncPrivateCache.end())
                {
                    privatedata = itor->second;
                    privatedata->m_callobj = this;
                    privatedata->m_cmdstr = format;
                    privatedata->type = type;
                }
                else
                {
                    privatedata = new tagPrivateData;
                    privatedata->m_callobj = this;
                    privatedata->m_cmdstr = format;
                    privatedata->type = type;
                    m_redisAsyncPrivateCache.insert(std::make_pair(format,privatedata));
                }
            }
            if(privatedata)
            {
                int reply = redisvAsyncCommand(m_redis_async_context,&RedisConnector::redisAsyncCallback,(void*)privatedata, format, args);
            }
        }
        return nullptr;
    }
}


RedisConnector::~RedisConnector()
{
    disconnect();
    stdutils::OriMutexLocker locker(&m_cachemutex);
    auto itor = m_redisAsyncPrivateCache.begin();
    while(itor != m_redisAsyncPrivateCache.end())
    {
        tagPrivateData *&privatedata = itor->second;
        if(privatedata)
        {
            delete privatedata;
        }
        itor++;
    }
    m_redisAsyncPrivateCache.clear();
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
    }
    else if(ENUM_OPREATE_TYPE_ASYNC == m_type)
    {
        redisAsyncFree(m_redis_async_context);
    }
#ifdef USING_LIBUV_ASYNC
    uv_loop_close(m_loop);

#if 0
#else
    free(m_loop);
#endif
#else
    event_base_free(m_pBase);
#endif
}

void RedisConnector::setConnectIp(const char *ip, unsigned short port)
{
    m_ipaddress = ip;
    m_port = port;

    disconnectredis();

    connectredis();
}

void RedisConnector::init()
{
    connectredis();
}


void RedisConnector::syncconnectredis()
{
    m_redisContext = redisConnect(m_ipaddress.c_str(), m_port);
    if (nullptr == m_redisContext)
    {
        std::cout << "connect redis failed!" << std::endl;
        m_bsync_connected = false;
        return;
    }
    if(m_redisContext->err)
    {
        std::cout << "connect redis error!" << std::endl;
        redisFree(m_redisContext);
        m_redisContext = nullptr;
        m_bsync_connected = false;
        return;
    }
    m_bsync_connected = true;
}

void RedisConnector::syncdisconnectredis()
{
    if(m_redisContext)
    {
        redisFree(m_redisContext); // 断开连接
        m_redisContext = nullptr;
        m_bsync_connected = false;
    }
}

void RedisConnector::ansyconnectredis()
{
#ifdef USING_LIBUV_ASYNC
#if 0
    m_loop = uv_default_loop();
#else
    m_loop = (uv_loop_t*)malloc(sizeof(uv_loop_t));
    uv_loop_init(m_loop);
#endif
#else
    m_pBase = event_base_new();
#endif
#if 0
    m_redis_async_context = redisAsyncConnect(m_ipaddress.c_str(), m_port);
    if (nullptr == m_redis_async_context)
    {
        std::cout << "connect redis failed!" << std::endl;
    }
#else
    redisOptions options = {0};
    REDIS_OPTIONS_SET_TCP(&options, m_ipaddress.c_str(), m_port);
    struct timeval tv = {0};
    tv.tv_sec = 0;
    tv.tv_usec = 16*1000;
    options.connect_timeout = &tv;

//    struct timeval cmdtv = {0};
//    cmdtv.tv_sec = 5;
//    cmdtv.tv_usec = 0;//300*1000;
//    options.command_timeout = &cmdtv;

    m_redis_async_context = redisAsyncConnectWithOptions(&options);
    //m_redis_async_context->c.flags |= REDIS_NO_AUTO_FREE_REPLIES;
#endif
    if (m_redis_async_context->err) {
        std::cout << "connect redis failed!" << std::endl;
        redisAsyncFree(m_redis_async_context);
        m_redis_async_context = nullptr;
        return;
    }
    m_redis_async_context->data = this;
#ifdef USING_LIBUV_ASYNC
    redisLibuvAttach(m_redis_async_context,m_loop);
#else
    redisLibeventAttach(m_redis_async_context,m_pBase);
#endif

//    // 进入事件循环
//    redisAsyncHandleRead(m_redis_async_context);
//    redisAsyncHandleWrite(m_redis_async_context);
    redisAsyncSetConnectCallback(m_redis_async_context, &RedisConnector::redisAsyncConnectCallback);
    redisAsyncSetDisconnectCallback(m_redis_async_context, &RedisConnector::redisAsyncDisconnectCallback);
}

void RedisConnector::ansydisconnectredis()
{
    if(m_redis_async_context)
    {
        redisAsyncFree(m_redis_async_context); // 断开连接
        m_redis_async_context = nullptr;
        m_basync_connected = false;
    }
}

bool RedisConnector::isconnected()
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        return m_bsync_connected.load();
    }
    else
    {
        return m_basync_connected.load();
    }
}

void RedisConnector::connectredis()
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        syncconnectredis();
    }
    else if(ENUM_OPREATE_TYPE_ASYNC == m_type)
    {
        ansyconnectredis();
    }
    if(ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type ||
            ENUM_OPREATE_TYPE_ASYNC == m_type)
    {
        m_pReadThread = new stdutils::OriThread(std::bind(&RedisConnector::dealThread,this,std::placeholders::_1),this);
        m_pReadThread->start();
    }
}

void RedisConnector::disconnectredis()
{
    if (m_pReadThread != nullptr)
    {
        m_pReadThread->quit();
        m_pReadThread->join();
        delete m_pReadThread;
    }

    syncdisconnectredis();
    ansydisconnectredis();
}



bool RedisConnector::exec_cmd(const char *format, va_list args)
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        if(!m_bsync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return false;
        }
    }
    else
    {
        if(!m_basync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return false;
        }
    }
    return setCmd_binary(format, args);
}

bool RedisConnector::del(const char *prefix)
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        if(!m_bsync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return 0;
        }
    }
    else
    {
        if(!m_basync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return 0;
        }
    }


    int cursor = 0;

    do
    {
        QString cmd_scan = QString("SCAN %1 MATCH %2* COUNT 1000").arg(QString::number(cursor)).arg(QString(prefix));
        redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmd_scan.toStdString()));

        assert(reply != NULL);
        switch (reply->type)
        {
        case REDIS_REPLY_ARRAY:
        {
            if (reply->type == REDIS_REPLY_ARRAY && reply->elements >= 2)
            {
                // 第一个元素是游标，第二个元素是包含键值对的数组
                cursor = atoi(reply->element[0]->str);

                // 遍历匹配的 key 并逐个删除
                for (size_t i = 0; i < reply->element[1]->elements; ++i)
                {
                    const char *key = reply->element[1]->element[i]->str;
                    // 删除 key
                    //redisCommand(c, "DEL %s", key);
                    QString cmd_del = QString("DEL %1").arg(QString(key));
                    execRedisCmd(ENUM_DATA_OPREATE_DEL, cmd_del.toStdString(), cmd_del.toStdString());
                }

            }
        }break;
        default:break;
        }
        freeReplyObject(reply);
    } while (cursor != 0); // 当游标为 0 时表示迭代结束
    return true;
}

std::list<std::string> RedisConnector::get_all_match_key(const char *prefix)
{
    std::list<std::string> ret;
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        if(!m_bsync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return ret;
        }
    }
    else
    {
        if(!m_basync_connected.load())
        {
            std::cout << " redis unConnected "<< std::endl;
            return ret;
        }
    }


    int cursor = 0;

    do
    {
        QString cmd_scan = QString("SCAN %1 MATCH %2* COUNT 1000").arg(QString::number(cursor)).arg(QString(prefix));
        redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmd_scan.toStdString()));

        assert(reply != NULL);
        switch (reply->type)
        {
        case REDIS_REPLY_ARRAY:
        {
            if (reply->type == REDIS_REPLY_ARRAY && reply->elements >= 2)
            {
                // 第一个元素是游标，第二个元素是包含键值对的数组
                cursor = atoi(reply->element[0]->str);

                // 遍历匹配的 key 并逐个删除
                for (size_t i = 0; i < reply->element[1]->elements; ++i)
                {
                    const char *key = reply->element[1]->element[i]->str;
                    ret.push_back(key);
                }

            }
        }break;
        default:break;
        }
        freeReplyObject(reply);
    } while (cursor != 0); // 当游标为 0 时表示迭代结束
    return ret;
}


bool RedisConnector::subscribe(const std::string &channel)
{
    bool bret = false;
    if(ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
#if 1
        // SUBSCRIBE命令本身会造成线程阻塞等待通道里面发生消息，这里只做订阅通道，不接收通道消息
        // 通道消息的接收专门在observer_channel_message函数中的独立线程中进行
        // 只负责发送命令，不阻塞接收redis server响应消息，否则和notifyMsg线程抢占响应资源
        if (REDIS_ERR == redisAppendCommand(this->m_redisContext, "SUBSCRIBE %s", channel.c_str()))
        {
            std::cout<< "subscribe command failed!" << std::endl;
            return bret;
        }
        // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
        int done = 0;
        while (!done)
        {
            if (REDIS_ERR == redisBufferWrite(this->m_redisContext, &done))
            {
                std::cout<< "subscribe command failed!" << std::endl;
                return bret;
            }
        }
        bret = true;
#else
        std::string cmdstr = "SUBSCRIBE "+channel;
        redisReply* r = reinterpret_cast<redisReply*>(execRedisCmd(cmdstr));
        if(r == nullptr)
        {
            std::cout<<cmdstr<<"unsubscribe fail " <<std::endl;
        }
        if(r->type == REDIS_REPLY_STATUS)
        {
            std::cout<<cmdstr<<"unsubscribe success " <<std::endl;
            bret = true;
        }
        else
        {
            std::cout<<cmdstr<<"unsubscribe fail " <<std::endl;
        }
        freeReplyObject(r);
#endif
    }
    else
    {        
        std::string cmdstr = "SUBSCRIBE "+channel;
        execRedisCmd(ENUM_DATA_OPREATE_SUBSCRIBE, cmdstr, cmdstr);
    }
    return bret;
}

bool RedisConnector::unsubscribe(const std::string &channel)
{
    bool bret = false;
    if(ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
#if 1
        if (REDIS_ERR == redisAppendCommand(this->m_redisContext, "UNSUBSCRIBE %s", channel.c_str()))
        {
            std::cout << "unsubscribe command failed!" << std::endl;
            bret = false;
        }
        // redisBufferWrite可以循环发送缓冲区，直到缓冲区数据发送完毕（done被置为1）
        int done = 0;
        while (!done)
        {
            if (REDIS_ERR == redisBufferWrite(this->m_redisContext, &done))
            {
                std::cout << "unsubscribe command failed!" << std::endl;
                bret = false;
            }
        }
        bret = true;
#else
        std::string cmdstr = "UNSUBSCRIBE "+channel;
        execRedisCmd(ENUM_DATA_OPREATE_UNSUBSCRIBE, cmdstr);
#endif
    }
    else
    {
        std::string cmdstr = "UNSUBSCRIBE "+channel;
        execRedisCmd(ENUM_DATA_OPREATE_UNSUBSCRIBE, cmdstr, cmdstr);
    }
    return bret;
}


void RedisConnector::psubscribe(const std::string &patterns)
{
    std::string cmdstr = "PSUBSCRIBE "+ patterns;
    execRedisCmd(ENUM_DATA_OPREATE_PSUBSCRIBE, cmdstr, cmdstr);
}

void RedisConnector::unpsubscribe(const std::string &patterns)
{
    std::string cmdstr = "PUNSUBSCRIBE "+ patterns;
    execRedisCmd(ENUM_DATA_OPREATE_PUNSUBSCRIBE, cmdstr, cmdstr);
}

void *RedisConnector::execRedisCmd(ENUM_DATA_OPREATE type,const std::string &cmdstr,const std::string &cmdpartstr)
{
    if(ENUM_OPREATE_TYPE_SYNC == m_type ||
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        redisReply* r = reinterpret_cast<redisReply* >(execRedisSyncCmd(type, cmdstr));
        if(r == nullptr)
        {
            std::cout<<cmdstr<<" fail " <<std::endl;
        }
        if(r->type == REDIS_REPLY_STATUS)
        {
            std::cout<<cmdstr<<" success " <<std::endl;
        }
        else
        {
            std::cout<<cmdstr<<" fail " <<std::endl;
        }
        freeReplyObject(r);
     }
    else
    {
        int reply = execRedisAsyncCmd(type, cmdstr, cmdpartstr);
        if(reply == REDIS_ERR)
        {
            std::cout<<cmdstr<<" fail " <<std::endl;
        }
    }
     return nullptr;
}


void RedisConnector::dealCallbackData(void *r, void *p)
{
    redisReply *reply =reinterpret_cast<redisReply* >(r);
    if (reply == nullptr) return;
    tagPrivateData * pPrivateData =reinterpret_cast<tagPrivateData*>(p);
    /*订阅接口回调返回数组信息*/

    if(pPrivateData && pPrivateData->m_callobj)
    {
        switch (pPrivateData->type)
        {
        case RedisConnector::ENUM_DATA_OPREATE_GET:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        }break;
        case RedisConnector::ENUM_DATA_OPREATE_SET:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        }break;
        case RedisConnector::ENUM_DATA_OPREATE_PUBLISH:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
            // 订阅收到的消息是一个带三元素的数组
        }break;
        case RedisConnector::ENUM_DATA_OPREATE_SUBSCRIBE:
        {

        }break;
        case RedisConnector::ENUM_DATA_OPREATE_UNSUBSCRIBE:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        }break;
        case RedisConnector::ENUM_DATA_OPREATE_PSUBSCRIBE:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        }break;
        case RedisConnector::ENUM_DATA_OPREATE_PUNSUBSCRIBE:
        {
            //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        }break;
        default:
            break;
        }

        //std::cout<<pPrivateData->m_cmdstr<<" succeed"<<std::endl;
        // 订阅收到的消息是一个带三元素的数组
        if(m_deal_replydata_callback_func)
        {
            m_deal_replydata_callback_func(reply, pPrivateData->type, pPrivateData->m_cmdstr);
        }
    }


}


void RedisConnector::dealThread(void * pParam)
{
    if (pParam == nullptr)
    {
        return;
    }
    RedisConnector * pManager = reinterpret_cast<RedisConnector*>(pParam);
    if(!pManager)
    {
        return;
    }
    pManager->observer_channel_message();
#ifdef _MSC_VER
    stdutils::OriDateTime::sleep(1);
#else
    stdutils::OriDateTime::sleep(1);
#endif
}
void RedisConnector::observer_channel_message()
{
    if(ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
    {
        redisReply *reply = nullptr;
        while (REDIS_OK == redisGetReply(this->m_redisContext, (void **)&reply))
        {
            // 订阅收到的消息是一个带三元素的数组
            if(m_deal_replydata_callback_func)
            {
                m_deal_replydata_callback_func(reply,ENUM_DATA_OPREATE_SUBSCRIBE,"");
            }
            freeReplyObject(reply);
        }
        std::cout << ">>>>>>>>>>>>> observer_channel_message quit <<<<<<<<<<<<<" << std::endl;

    }
    else if(ENUM_OPREATE_TYPE_ASYNC == m_type)
    {
#ifdef USING_LIBUV_ASYNC
     uv_run(m_loop, UV_RUN_DEFAULT);
#else
#if 1
        event_base_dispatch(m_pBase);
#else
        event_base_loop(m_pBase,0);
#endif
#endif
    }
}

void *RedisConnector::execRedisSyncCmd(ENUM_DATA_OPREATE type,const std::string &cmdstr)
{
    void * reply = nullptr;
    if(m_redisContext && m_bsync_connected.load())
    {
        reply = redisCommand(m_redisContext, cmdstr.c_str());
        redisReply* r = reinterpret_cast<redisReply*>(reply);
        assert(reply != NULL);
        if(r)
        {
            switch (r->type)
            {
            case REDIS_REPLY_STRING:
            {
                //1 字符串
            }
                break;
            case REDIS_REPLY_ARRAY:
            {
                //2 数组，多个reply，通过element数组以及elements数组大小访问
            }
                break;
            case REDIS_REPLY_INTEGER:
            {
                //3 整型
            }
                break;
            case REDIS_REPLY_NIL:
            {
                //4空 ，没有数据
            }
                break;
            case REDIS_REPLY_STATUS:
            {
                //5 状态，str字符串以及len
            }
                break;
            case REDIS_REPLY_ERROR:
            {
                //6 错误，同STATUS
            }
                break;
            case REDIS_REPLY_DOUBLE:
            {
            }
                break;
            case REDIS_REPLY_BOOL:
            {
            }
                break;
            case REDIS_REPLY_MAP:
            {
            }
                break;
            case REDIS_REPLY_SET:
            {
            }
                break;
            case REDIS_REPLY_ATTR:
            {
            }
                break;
            case REDIS_REPLY_PUSH:
            {
            }
                break;
            case REDIS_REPLY_BIGNUM:
            {
            }
                break;
            case REDIS_REPLY_VERB:
            {
            }
                break;
            }
        }
    }
    return reply;
}

int RedisConnector::execRedisAsyncCmd(ENUM_DATA_OPREATE type, const std::string &cmdstr, const std::string &cmdpartstr)
{
    int reply =  -1;
    if(m_redis_async_context || m_basync_connected.load())
    {
        tagPrivateData *privatedata = nullptr;
        {
            stdutils::OriMutexLocker locker(&m_cachemutex);
            auto itor = std::find_if(m_redisAsyncPrivateCache.begin(),
                                     m_redisAsyncPrivateCache.end(),[cmdpartstr](auto &item){
                                         return item.first == cmdpartstr;
                                     });
            if(itor != m_redisAsyncPrivateCache.end())
            {
                privatedata = itor->second;
                privatedata->m_callobj = this;
                privatedata->m_cmdstr = cmdstr;
                privatedata->type = type;
            }
            else
            {
                privatedata = new tagPrivateData;
                privatedata->m_callobj = this;
                privatedata->m_cmdstr = cmdstr;
                privatedata->type = type;
                m_redisAsyncPrivateCache.insert(std::make_pair(cmdpartstr,privatedata));
            }
        }
        if(privatedata)
        {
            reply = redisAsyncCommand(m_redis_async_context,&RedisConnector::redisAsyncCallback,(void*)privatedata, cmdstr.c_str());
        }
    }
    return reply;
}

void RedisConnector::redisPushCallback(void *param1, void *param2)
{

}

void RedisConnector::redisAsyncPushCallback(redisAsyncContext *, void *)
{

}

void RedisConnector::redisAsyncCallback(redisAsyncContext *c, void *r, void *p)
{
    redisReply *reply =reinterpret_cast<redisReply* >(r);
    if (reply == nullptr) return;
    tagPrivateData * pPrivateData =reinterpret_cast<tagPrivateData*>(p);
    /*订阅接口回调返回数组信息*/

    if(pPrivateData && pPrivateData->m_callobj)
    {
        pPrivateData->m_callobj->dealCallbackData(r,p);
//        if(RedisConnector::ENUM_DATA_OPREATE_SUBSCRIBE != pPrivateData->type)
//        {
//            delete pPrivateData;
//        }
    }
}

void RedisConnector::redisAsyncDisconnectCallback(const redisAsyncContext *c, int status)
{
    if (status != REDIS_OK) {
        std::cout << ">>>>>>>>>>>>> redis Disconnected Error <<<<<<<<<<<<<" <<c->errstr<< std::endl;
        return;
    }
    RedisConnector * pSelfClass =reinterpret_cast<RedisConnector*>(c->data);
    if(pSelfClass)
    {
        pSelfClass->set_Async_connected(true);
    }
}

void RedisConnector::redisAsyncConnectCallback(const redisAsyncContext *c, int status)
{
    if (status != REDIS_OK) {
        std::cout << ">>>>>>>>>>>>> redis Connected Error <<<<<<<<<<<<<" <<c->errstr<< std::endl;
        return;
    }
    RedisConnector * pSelfClass =reinterpret_cast<RedisConnector*>(c->data);
    if(pSelfClass)
    {
        pSelfClass->set_Async_connected(true);
    }
}

void RedisConnector::set_deal_replydata_callback_func(DEAL_REPLYDATA_CALLBACK_FUNC newDeal_replydata_callback_func)
{
    m_deal_replydata_callback_func = std::move(newDeal_replydata_callback_func);
}

void RedisConnector::set_Async_connected(bool bconnected)
{
    std::cout << ">>>>>>>>>>>>> redis DisConnected/Connected callback <<<<<<<<<<<<<" <<(bconnected ? "connected":"disconnected")<< std::endl;
    m_basync_connected.store(bconnected);
}

