#ifndef REDISDATA_H
#define REDISDATA_H

#include "gaeactor_utils_global.h"
#include <QObject>
#include <iostream>
#include <functional>
#include <map>

//#define USING_SYNC

#include "redisconnector.h"
typedef  std::function<void(const char*, const char*,RedisConnector::ENUM_DATA_OPREATE ,const std::string & )> REDIS_CALL_BACK_FUNC;
class event_base;

class GAEACTOR_UTILS_EXPORT RedisData : public QObject
{
    Q_OBJECT
public:
    enum ENUM_DATA_OPREATE
    {
        ENUM_DATA_OPREATE_GET,
        ENUM_DATA_OPREATE_SET,
        ENUM_DATA_OPREATE_PUBLISH,
        ENUM_DATA_OPREATE_SUBSCRIBE,
        ENUM_DATA_OPREATE_UNSUBSCRIBE,
        ENUM_DATA_OPREATE_PSUBSCRIBE,
        ENUM_DATA_OPREATE_PUNSUBSCRIBE

    };
    ~RedisData();
    static RedisData& getInstance();
    void setConnectIp(const char * ip = "127.0.0.1", unsigned short port = 6379);
    void init();

    template<class T>
    bool get(const std::string& key, T& value)
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            return m_get_Connector->get(key,value);
        }
        return false;
    }

    template<class T>
    bool set(const std::string& key, const T& value, bool bAdd = true)
    {
        if(m_set_Connector && m_set_Connector->isconnected())
        {
            return m_set_Connector->set(key,value, bAdd);
        }
        return false;
    }





    template<class T>
    bool publish(const std::string& channel, const T& value)
    {
        if(m_publish_Connector && m_publish_Connector->isconnected())
        {
            return m_publish_Connector->publish(channel,value);
        }
        return false;

    }

    template<class T>
    bool get_hash(const std::string& filedkey,const std::string& key, T& value)
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            return m_get_Connector->get_hash(filedkey, key, value);
        }
        return false;
    }

    template<class T>
    bool get_hash_map(const std::string& filedkey,std::unordered_map<QString,T>& _hashmap_val)
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            return m_get_Connector->get_hash_map(filedkey, _hashmap_val);
        }
        return false;
    }


    template<class T>
    int get_hash_map_by_cursor(const std::string& filedkey,std::unordered_map<QString,T>& _hashmap_val,int cursor , int count)
    {
        if(m_get_Connector && m_get_Connector->isconnected())
        {
            return m_get_Connector->get_hash_map_by_cursor(filedkey, _hashmap_val, cursor, count);
        }
        return 0;
    }

    template<class T>
    bool set_hash(const std::string& filedkey,const std::string& key, const T& value, bool bAdd = true)
    {
        if(m_set_Connector && m_set_Connector->isconnected())
        {
            return m_set_Connector->set_hash(filedkey, key, value, bAdd);
        }
        return false;
    }

    template<class T>
    bool publish_hash(const std::string& channel, const T& value)
    {
        if(m_publish_Connector && m_publish_Connector->isconnected())
        {
            return m_publish_Connector->publish_hash(channel, value);
        }
        return false;

    }
    ////////////////////////////////////////////////////////////

    bool set_key_binary(const std::string& key, unsigned char* value, size_t ilen);

    bool set_hashkey_binary(const std::string& key,const std::string& filedkey, unsigned char* value, size_t ilen);

    bool exec_cmd(bool bExcAync, const char *format, ...);

    bool del(bool bExcAync, const char* prefix);


    std::list<std::string> get_all_match_key(const char* prefix);


    bool subscribe(const std::string& channel);
    bool unsubscribe(const std::string&  channel);
    void unsubscribe();

    void psubscribe(const std::string &patterns);
    void unpsubscribe(const std::string &patterns);
    void unpsubscribe();

    void append_notify_handler(REDIS_CALL_BACK_FUNC fn);

private:
    explicit RedisData(QObject *parent = nullptr);
    RedisData(RedisData const&) = delete;
    void operator=(RedisData const&) = delete;

private:
    void clear();
    bool WSAInit();
    bool WSADeinit();
    void dealReplyData(const redisReply *reply, RedisConnector::ENUM_DATA_OPREATE type, const std::string &cmdstr);
private:
    bool m_bWSAStartup;
    RedisConnector * m_get_Connector;
    RedisConnector * m_set_Connector;
    RedisConnector * m_subscribe_Connector;
    RedisConnector * m_publish_Connector;

    std::string m_ipaddress;
    unsigned short m_port;

    std::list<REDIS_CALL_BACK_FUNC> m_notify_message_handler;
    std::list <std::string> m_subscribechannels;
    std::list <std::string> m_psubscribepatterns;
};

#endif // REDISDATA_H
