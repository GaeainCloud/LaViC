#ifndef REDISCONNECTOR_H
#define REDISCONNECTOR_H
#include "gaeactor_utils_global.h"
#include <QObject>
#include <hiredis/hiredis.h>

#include <iostream>
#include <functional>
#include <map>
#include "./src/OriginalMutex.h"

#include "./src/OriginalThread.h"


#define USING_LIBUV_ASYNC

#ifdef USING_LIBUV_ASYNC
#include <uv.h>
#else
class event_base;
#endif
struct tagPrivateData;
class GAEACTOR_UTILS_EXPORT RedisConnector : public QObject
{
    Q_OBJECT
public:
    enum ENUM_OPREATE_TYPE
    {
        ENUM_OPREATE_TYPE_SYNC,
        ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE,
        ENUM_OPREATE_TYPE_ASYNC
    };
    enum ENUM_DATA_OPREATE
    {
        ENUM_DATA_OPREATE_GET,
        ENUM_DATA_OPREATE_SET,
        ENUM_DATA_OPREATE_DEL,
        ENUM_DATA_OPREATE_PUBLISH,
        ENUM_DATA_OPREATE_SUBSCRIBE,
        ENUM_DATA_OPREATE_UNSUBSCRIBE,
        ENUM_DATA_OPREATE_PSUBSCRIBE,
        ENUM_DATA_OPREATE_PUNSUBSCRIBE
    };
    typedef std::function<void(const redisReply *, RedisConnector::ENUM_DATA_OPREATE,const std::string &)> DEAL_REPLYDATA_CALLBACK_FUNC;

    explicit RedisConnector(ENUM_OPREATE_TYPE _type, const char *ip, unsigned short port, QObject *parent = nullptr);
    ~RedisConnector();
    void setConnectIp(const char * ip = "127.0.0.1", unsigned short port = 6379);
    void init();
    void connectredis();
    void disconnectredis();

    void syncconnectredis();
    void syncdisconnectredis();
    void ansyconnectredis();
    void ansydisconnectredis();

    bool isconnected();

    template<class T>
    bool get(const std::string& key, T& value)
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
        return getCmd("GET",key, value);
    }

    template<class T>
    bool set(const std::string& key, const T& value,bool bAdd = true)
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
        if(bAdd)
        {
            return setCmd("SET", ENUM_DATA_OPREATE_SET, key, value);
        }
        else
        {
            return setCmd("DEL", ENUM_DATA_OPREATE_DEL, key, value);
        }
    }

    template<class T>
    bool publish(const std::string& channel, const T& value)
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
        return setCmd("SET", ENUM_DATA_OPREATE_PUBLISH, channel, value);
    }

    /////////////////////////////////////////////////////////////////////////////

    template<class T>
    int get_hash_map_by_cursor(const std::string& filedkey,std::unordered_map<QString,T>& _hashmap_val,int cursor , int count)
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

        int ret = 0;
        if(std::is_same<T,std::string>::value)
        {
            get_hash_map(filedkey, _hashmap_val);
        }
        else
        {
            QString cmd = QString("HSCAN %1 %2 MATCH * COUNT %3").arg(QString::fromStdString(filedkey)).arg(QString::number(cursor)).arg(QString::number(count));
            std::string cmdstr = cmd.toStdString();
            redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

            assert(reply != NULL);
            switch (reply->type)
            {
            case REDIS_REPLY_ARRAY:
            {
                if (reply->type == REDIS_REPLY_ARRAY && reply->elements >= 2)
                {
                    // 第一个元素是游标，第二个元素是包含键值对的数组
                    ret = atoi(reply->element[0]->str);

                    for (size_t i = 0; i < reply->element[1]->elements; i += 2)
                    {
                        if (reply->element[1]->element[i]->str != NULL && reply->element[1]->element[i + 1]->str != NULL)
                        {
                            std::string key = std::string(reply->element[1]->element[i]->str, reply->element[1]->element[i]->len);
                            std::string val = std::string(reply->element[1]->element[i+1]->str, reply->element[1]->element[i+1]->len);
                            T value;
                            if(std::is_same<T,int64_t>::value)
                            {
                                value = std::stoll(val);
                            }
                            else if(std::is_same<T,int32_t>::value)
                            {
                                value = std::stol(val);
                            }
                            if(std::is_same<T,uint64_t>::value)
                            {
                                value = std::stoull(val);
                            }
                            else if(std::is_same<T,uint32_t>::value)
                            {
                                value = std::stoul(val);
                            }
                            else if(std::is_same<T,double>::value)
                            {
                                value = std::stod(val);
                            }
                            else if(std::is_same<T,float>::value)
                            {
                                value = std::stof(val);
                            }
                            else if(std::is_same<T,bool>::value)
                            {
                                value = std::stoi(val);
                            }
                            _hashmap_val.insert(std::make_pair(QString::fromStdString(key), std::move(value)));
                            //std::cout << "Field: " << reply->element[i]->str << ", Value: " << reply->element[i + 1]->str << std::endl;
                        }
                    }
                }
            }break;
            default:
            {

            }
            break;
            }
            freeReplyObject(reply);
        }
        return ret;
    }

    int get_hash_map_by_cursor(const std::string& filedkey,std::unordered_map<QString,std::string>& _hashmap_val,int cursor , int count)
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

        int ret = 0;
        QString cmd = QString("HSCAN %1 %2 MATCH * COUNT %3").arg(QString::fromStdString(filedkey)).arg(QString::number(cursor)).arg(QString::number(count));
        std::string cmdstr = cmd.toStdString();
        redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

        assert(reply != NULL);
        switch (reply->type)
        {
        case REDIS_REPLY_ARRAY:
        {
            if (reply->type == REDIS_REPLY_ARRAY && reply->elements >= 2)
            {
                // 第一个元素是游标，第二个元素是包含键值对的数组
                ret = atoi(reply->element[0]->str);

                for (size_t i = 0; i < reply->element[1]->elements; i += 2)
                {
                    if (reply->element[1]->element[i]->str != NULL && reply->element[1]->element[i + 1]->str != NULL)
                    {
                        std::string key = std::string(reply->element[1]->element[i]->str, reply->element[1]->element[i]->len);
                        std::string val = std::string(reply->element[1]->element[i+1]->str, reply->element[1]->element[i+1]->len);
                        _hashmap_val.insert(std::make_pair(QString::fromStdString(key), std::move(val)));
                        //std::cout << "Field: " << reply->element[i]->str << ", Value: " << reply->element[i + 1]->str << std::endl;
                    }
                }
            }
        }break;
        default:
        {

        }
        break;
        }
        freeReplyObject(reply);
        return ret;
    }

    template<class T>
    bool get_hash_map(const std::string& filedkey,std::unordered_map<QString,T>& _hashmap_val)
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

        bool ret = false;
        if(std::is_same<T,std::string>::value)
        {
            get_hash_map(filedkey, _hashmap_val);
        }
        else
        {
            std::string cmdstr = "HGETALL " + filedkey;
            redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

            assert(reply != NULL);
            switch (reply->type)
            {
            case REDIS_REPLY_ARRAY:
            {
                for (size_t i = 0; i < reply->elements; i += 2) {
                    if (reply->element[i]->str != NULL &&
                        reply->element[i + 1]->str != NULL)
                    {
                        std::string key = std::string(reply->element[i]->str, reply->element[i]->len);

                        T value;

                        std::string val = std::string(reply->element[i+1]->str, reply->element[i+1]->len);
                        if(std::is_same<T,int64_t>::value)
                        {
                            value = std::stoll(val);
                        }
                        else if(std::is_same<T,int32_t>::value)
                        {
                            value = std::stol(val);
                        }
                        if(std::is_same<T,uint64_t>::value)
                        {
                            value = std::stoull(val);
                        }
                        else if(std::is_same<T,uint32_t>::value)
                        {
                            value = std::stoul(val);
                        }
                        else if(std::is_same<T,double>::value)
                        {
                            value = std::stod(val);
                        }
                        else if(std::is_same<T,float>::value)
                        {
                            value = std::stof(val);
                        }
                        else if(std::is_same<T,bool>::value)
                        {
                            value = std::stoi(val);
                        }
                        _hashmap_val.insert(std::make_pair(QString::fromStdString(key), std::move(value)));
                        //std::cout << "Field: " << reply->element[i]->str << ", Value: " << reply->element[i + 1]->str << std::endl;
                    }
                }
                ret = true;
            }break;
            default:
            {

            }
            break;
            }
            freeReplyObject(reply);
        }
        return ret;
    }


    bool get_hash_map(const std::string& filedkey,std::unordered_map<QString,std::string>& _hashmap_val)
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

        bool ret = false;
        std::string cmdstr = "HGETALL " + filedkey;
        redisReply* reply = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

        assert(reply != NULL);
        switch (reply->type)
        {
        case REDIS_REPLY_ARRAY:
        {
            for (size_t i = 0; i < reply->elements; i += 2) {
                if (reply->element[i]->str != NULL &&
                    reply->element[i + 1]->str != NULL)
                {
                    std::string key = std::string(reply->element[i]->str, reply->element[i]->len);
                    std::string value = std::string(reply->element[i + 1]->str, reply->element[i + 1]->len);
                    _hashmap_val.insert(std::make_pair(QString::fromStdString(key), std::move(value)));
                    //std::cout << "Field: " << reply->element[i]->str << ", Value: " << reply->element[i + 1]->str << std::endl;
                }
            }
            ret = true;
        }break;
        default:
        {

        }
        break;
        }
        freeReplyObject(reply);
        return ret;
    }


    template<class T>
    bool get_hash(const std::string& filedkey, const std::string& key, T& value)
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
        return getCmd("HGET "+filedkey, key, value);
    }

    template<class T>
    bool set_hash(const std::string& filedkey, const std::string& key, const T& value,bool bAdd = true)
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
        if(bAdd)
        {
            return setCmd("HSET "+filedkey, ENUM_DATA_OPREATE_SET, key, value);
        }
        else
        {
            return setCmd("HDEL "+filedkey, ENUM_DATA_OPREATE_DEL, key, value);
        }
    }

    template<class T>
    bool publish_hash(const std::string& channel, const T& value)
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
        return setCmd("HSET "+channel,ENUM_DATA_OPREATE_PUBLISH,channel, value);
    }

    /////////////////////////////////////////////////////////////////////////////

    bool exec_cmd(const char *format, va_list args);

    bool del(const char* prefix);
    std::list<std::string> get_all_match_key(const char *prefix);
    bool subscribe(const std::string& channel);
    bool unsubscribe(const std::string&  channel);

    void psubscribe(const std::string &patterns);
    void unpsubscribe(const std::string &patterns);

    void set_Async_connected(bool bAsync_connected);

    void set_deal_replydata_callback_func(DEAL_REPLYDATA_CALLBACK_FUNC newDeal_replydata_callback_func);

private:
    RedisConnector(RedisConnector const&) = delete;
    void operator=(RedisConnector const&) = delete;

private:

    template<class T>
    bool getCmd(const std::string & cmd, const std::string& key, T& value)
    {
        bool ret = false;
        if(std::is_same<T,std::string>::value)
        {
            getCmd(cmd, key, value);
        }
        else
        {
            std::string cmdstr = cmd +" " + key;
            redisReply* r = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

            assert(r != NULL);
            switch (r->type)
            {
            case REDIS_REPLY_STRING:
            {
                std::string val = std::string(r->str, r->len);
                if(std::is_same<T,int64_t>::value)
                {
                    value = std::stoll(val);
                }
                else if(std::is_same<T,int32_t>::value)
                {
                    value = std::stol(val);
                }
                if(std::is_same<T,uint64_t>::value)
                {
                    value = std::stoull(val);
                }
                else if(std::is_same<T,uint32_t>::value)
                {
                    value = std::stoul(val);
                }
                else if(std::is_same<T,double>::value)
                {
                    value = std::stod(val);
                }
                else if(std::is_same<T,float>::value)
                {
                    value = std::stof(val);
                }
                else if(std::is_same<T,bool>::value)
                {
                    //sscanf_s(r->str,"%d",(bool*)&value);
                }
                //            else if(std::is_same<T,std::string>::value )
                //            {
                //                value = std::string(r->str, r->len);
                //            }
            }break;
            case REDIS_REPLY_ARRAY:
            {

            }
            break;
            case REDIS_REPLY_DOUBLE:
            {
                value = r->dval;
                ret = true;
            }break;
            case REDIS_REPLY_INTEGER:
            {
                value = r->integer;
                ret = true;
            }break;
            case REDIS_REPLY_NIL:
            case REDIS_REPLY_BOOL:
            case REDIS_REPLY_MAP:
            case REDIS_REPLY_SET:
            case REDIS_REPLY_ATTR:
            case REDIS_REPLY_PUSH:
            case REDIS_REPLY_BIGNUM:
            case REDIS_REPLY_VERB:
            {

            }
            break;
            }
            freeReplyObject(r);
        }
        return ret;
    }


    bool getCmd(const std::string & cmd ,const std::string& key,std::string& val)
    {
        bool ret = false;
        std::string cmdstr = cmd + " " + key;
        redisReply* r = reinterpret_cast<redisReply*>(execRedisSyncCmd(ENUM_DATA_OPREATE_GET, cmdstr));

        assert(r != NULL);
        switch (r->type)
        {
        case REDIS_REPLY_STRING:
        {
            val= std::string(r->str, r->len);
            ret = true;
        }break;
        default:
        {

        }
        break;
        }
        freeReplyObject(r);
        return ret;
    }

    bool setCmd_binary(const char *format, va_list args)
    {
        ENUM_DATA_OPREATE type = ENUM_DATA_OPREATE_SET;
        bool ret = false;
        if(ENUM_OPREATE_TYPE_SYNC == m_type ||
            ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
        {
            redisReply* r = reinterpret_cast<redisReply*>(execRedisCmd_binary(type,format,args));
            if(r == nullptr)
            {
                //                std::cout<<cmdstr<<"redisCommand fail " <<std::endl;
                return ret;
            }
            if(r->type != REDIS_REPLY_ERROR)
            {
                //std::cout<<cmdstr<<" success " <<std::endl;
                ret = true;
            }
            else
            {
                //std::cout<<cmdstr<<" fail " <<std::endl;
                ret = false;
            }
            freeReplyObject(r);
        }
        else
        {
            execRedisCmd_binary(type,format,args);
        }
        return ret;
    }


    bool setCmd(const std::string & cmd,ENUM_DATA_OPREATE type, const std::string& key, const char*& value)
    {
        return setCmd(cmd, type, key, std::string(value));
    }

    bool setCmd(const std::string & cmd,ENUM_DATA_OPREATE type, const std::string& key, const std::string& value)
    {
        bool ret = false;
        std::string cmdstr;
        std::string cmdpartstr;
        switch (type)
        {
        case ENUM_DATA_OPREATE_SET:
        case ENUM_DATA_OPREATE_DEL:
        {
            cmdpartstr= cmd;
        }break;
        case ENUM_DATA_OPREATE_PUBLISH:cmdpartstr = "PUBLISH";break;
        default:break;
        }
        cmdpartstr += " ";
        cmdpartstr += key;
        cmdstr = cmdpartstr;
        cmdstr += " ";
        cmdstr += value;
        //std::cout<<cmdstr<<" std::string " <<std::endl;
        if(ENUM_OPREATE_TYPE_SYNC == m_type ||
            ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
        {
            redisReply* r = reinterpret_cast<redisReply*>(execRedisCmd(type,cmdstr,cmdpartstr));
            if(r == nullptr)
            {
                std::cout<<cmdstr<<"redisCommand fail " <<std::endl;
                return ret;
            }
            if(r->type != REDIS_REPLY_ERROR)
            {
                //std::cout<<cmdstr<<" success " <<std::endl;
                ret = true;
            }
            else
            {
                //std::cout<<cmdstr<<" fail " <<std::endl;
                ret = false;
            }
            freeReplyObject(r);
        }
        else
        {
            execRedisCmd(type,cmdstr,cmdpartstr);
        }
        return ret;
    }

    template<class T>
    bool setCmd(const std::string & cmd, ENUM_DATA_OPREATE type, const std::string& key, const T& value)
    {
        bool ret = false;

        if(std::is_same<T,std::string>::value)
        {
            ret = setCmd(cmd, type,key,value);
        }
        else if(std::is_same<T,const char*>::value)
        {
            ret = setCmd(cmd, type,key,value);
        }
        else
        {

            std::string cmdstr;
            std::string cmdpartstr;
            switch (type)
            {
            case ENUM_DATA_OPREATE_SET:
            case ENUM_DATA_OPREATE_DEL:
            {
                cmdpartstr = cmd;
            }break;
            case ENUM_DATA_OPREATE_PUBLISH:cmdpartstr = "PUBLISH";break;
            default:break;
            }
            cmdpartstr += " ";
            cmdpartstr += key;
            cmdstr = cmdpartstr;
            cmdstr += " ";
            cmdstr += std::to_string(value);


            if(ENUM_OPREATE_TYPE_SYNC == m_type ||
                ENUM_OPREATE_TYPE_SYNC_SUBSCRIBE == m_type)
            {
                redisReply* r = reinterpret_cast<redisReply*>(execRedisCmd(type, cmdstr, cmdpartstr));
                if(r == nullptr)
                {
                    std::cout<<cmdstr<<"redisCommand fail " <<std::endl;
                    return ret;
                }
                if(r->type != REDIS_REPLY_ERROR)
                {
                    //std::cout<<cmdstr<<" success " <<std::endl;
                    ret = true;
                }
                else
                {
                    //std::cout<<cmdstr<<" fail " <<std::endl;
                    ret = false;
                }
                freeReplyObject(r);
            }
            else
            {
                execRedisCmd(type, cmdstr, cmdpartstr);
            }
        }

        return ret;
    }

    //////////////////////////////////////////////////////////////////////////////////////
    void * execRedisCmd_binary(ENUM_DATA_OPREATE type, const char *format, va_list args);

    void * execRedisCmd(ENUM_DATA_OPREATE type, const std::string& cmdstr, const std::string &cmdpartstr);
    void dealCallbackData( void *r, void *p);
    void dealThread(void *pParam);
    void observer_channel_message();
    void * execRedisSyncCmd(ENUM_DATA_OPREATE type,const std::string& cmdstr);
    int execRedisAsyncCmd(ENUM_DATA_OPREATE type,const std::string& cmdstr, const std::string &cmdpartstr);
    static void redisPushCallback(void * param1, void *param2);
    static void redisAsyncPushCallback(struct redisAsyncContext *, void *);
    static void redisAsyncCallback(struct redisAsyncContext*c, void*r, void*p);
    static void redisAsyncDisconnectCallback(const struct redisAsyncContext*c, int status);
    static void redisAsyncConnectCallback(const struct redisAsyncContext*c, int status);
private:
    stdutils::OriThread *m_pReadThread;
    redisContext* m_redisContext;
    std::atomic<bool> m_bsync_connected;
    redisAsyncContext * m_redis_async_context;
    std::atomic<bool> m_basync_connected;
#ifdef USING_LIBUV_ASYNC
    uv_loop_t* m_loop;
#else
    event_base *m_pBase;
#endif
    std::string m_ipaddress;
    unsigned short m_port;

    ENUM_OPREATE_TYPE m_type;

    stdutils::OriMutexLock m_cachemutex;
    std::map<std::string,tagPrivateData *> m_redisAsyncPrivateCache;

    DEAL_REPLYDATA_CALLBACK_FUNC m_deal_replydata_callback_func;

};

#endif // REDISDATA_H
